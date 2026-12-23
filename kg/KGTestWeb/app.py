import json
import random
import re
import secrets
import os
from datetime import datetime
from pathlib import Path

from flask import Flask, render_template, request, redirect, url_for, session, flash, abort

BASE = Path(__file__).parent
STORE = BASE / 'data' / 'store.json'
TESTS_FILE = BASE / 'tests.json'
ADMIN_PASSWORD = os.environ.get('ADMIN_PASSWORD', 'admin123')

RANDOM_TOKEN = re.compile(r'\$r\(\s*(-?\d+)\s*;\s*(-?\d+)\s*\)')

app = Flask(__name__)
app.secret_key = os.environ.get('SECRET_KEY', secrets.token_hex(32))


def load_tests():
    with open(TESTS_FILE, encoding='utf-8') as f:
        return json.load(f)


def load_store():
    if not STORE.exists():
        return {'codes': {}}
    with open(STORE, encoding='utf-8') as f:
        return json.load(f)


def save_store(store):
    STORE.parent.mkdir(parents=True, exist_ok=True)
    with open(STORE, 'w', encoding='utf-8') as f:
        json.dump(store, f, ensure_ascii=False, indent=2)


def fill_random(text):
    def repl(m):
        a, b = int(m.group(1)), int(m.group(2))
        lo, hi = min(a, b), max(a, b)
        return str(random.randint(lo, hi))
    return RANDOM_TOKEN.sub(repl, text)


def new_code(store):
    while True:
        code = secrets.token_hex(4).upper()
        if code not in store['codes']:
            return code


def generate_test(test_number):
    tests = load_tests()
    test = tests.get(str(test_number))
    if not test:
        return None
    slots = list(test.keys())
    random.shuffle(slots)
    questions = []
    for slot in slots:
        variants = test[slot]
        text = random.choice(variants)
        questions.append({'slot': slot, 'text': fill_random(text)})
    return questions


@app.route('/')
def index():
    tests = load_tests()
    test_numbers = sorted((int(k) for k in tests))
    return render_template('index.html', test_numbers=test_numbers)


@app.route('/generate', methods=['POST'])
def generate():
    number_raw = (request.form.get('test_number') or '').strip()
    if not number_raw.isdigit():
        flash('Введите номер теста (целое число).', 'error')
        return redirect(url_for('index'))
    number = int(number_raw)
    questions = generate_test(number)
    if questions is None:
        flash(f'Тест №{number} не найден. Доступны: {", ".join(load_tests().keys())}', 'error')
        return redirect(url_for('index'))
    store = load_store()
    code = new_code(store)
    store['codes'][code] = {
        'code': code,
        'test_number': number,
        'created_at': datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
        'questions': questions,
        'submissions': [],
        'grades': {}
    }
    save_store(store)
    return redirect(url_for('student_test', code=code, new='1'))


@app.route('/test/<code>', methods=['GET', 'POST'])
def student_test(code):
    store = load_store()
    entry = store['codes'].get(code.upper())
    if not entry:
        abort(404)
    if request.method == 'POST':
        answers = []
        for i, q in enumerate(entry['questions']):
            answers.append((request.form.get(f'answer_{i}') or '').strip())
        entry['submissions'].append({
            'answers': answers,
            'submitted_at': datetime.now().strftime('%Y-%m-%d %H:%M:%S')
        })
        save_store(store)
        flash('Ответы отправлены.', 'success')
        return redirect(url_for('student_test', code=entry['code']))
    latest = entry['submissions'][-1] if entry['submissions'] else None
    return render_template('test.html', entry=entry, latest=latest, new=request.args.get('new') == '1')


@app.route('/find', methods=['POST'])
def find():
    code = (request.form.get('code') or '').strip().upper()
    store = load_store()
    if code not in store['codes']:
        flash('Тест с таким кодом не найден.', 'error')
        return redirect(url_for('index'))
    return redirect(url_for('student_test', code=code))


@app.route('/admin')
def admin_index():
    if not session.get('admin'):
        return render_template('admin.html', found=False)
    return render_template('admin.html', found=False)


@app.route('/admin/login', methods=['POST'])
def admin_login():
    if request.form.get('password') == ADMIN_PASSWORD:
        session['admin'] = True
        return redirect(url_for('admin_index'))
    flash('Неверный пароль.', 'error')
    return redirect(url_for('admin_index'))


@app.route('/admin/logout', methods=['POST'])
def admin_logout():
    session.pop('admin', None)
    return redirect(url_for('admin_index'))


@app.route('/admin/lookup')
def admin_lookup():
    if not session.get('admin'):
        return redirect(url_for('admin_index'))
    code = (request.args.get('code') or '').strip().upper()
    if code:
        return redirect(url_for('admin_check', code=code))
    return redirect(url_for('admin_index'))


@app.route('/admin/<code>', methods=['GET', 'POST'])
def admin_check(code):
    if not session.get('admin'):
        return redirect(url_for('admin_index'))
    store = load_store()
    entry = store['codes'].get(code.upper())
    if not entry:
        abort(404)
    if request.method == 'POST':
        action = request.form.get('action')
        idx = request.form.get('idx')
        if action in ('correct', 'incorrect', 'clear') and idx is not None and idx.isdigit():
            i = int(idx)
            if i < len(entry['questions']):
                if action == 'correct':
                    entry['grades'][str(i)] = True
                elif action == 'incorrect':
                    entry['grades'][str(i)] = False
                else:
                    entry['grades'].pop(str(i), None)
                save_store(store)
        return redirect(url_for('admin_check', code=entry['code']))
    latest = entry['submissions'][-1] if entry['submissions'] else None
    grades = entry.get('grades', {})
    total = len(entry['questions'])
    correct = sum(1 for v in grades.values() if v)
    graded = len(grades)
    return render_template('admin.html', found=True, entry=entry, latest=latest,
                           correct=correct, graded=graded, total=total)


if __name__ == '__main__':
    app.run(debug=True, port=5000)
