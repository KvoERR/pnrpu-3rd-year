export const RENDERER_HTML = `<!doctype html>
<html><head><meta charset="utf-8" /></head><body style="margin:0">
<script>
(function () {
  var DPI = 300, PX_PER_MM = DPI / 25.4;
  var TAPE_HEIGHT = Math.round(57 * PX_PER_MM);
  var COLUMN_WIDTH = Math.round(60 * PX_PER_MM);
  var COLUMN_GAP = Math.round(6 * PX_PER_MM);
  var TAPE_MARGIN = 16, SIDE_MARGIN = 18;
  var QUESTION_FONT = 44, QUESTION_STEP = 54;
  var TITLE_FONT = 50, TITLE_STEP = 62;

  var FONT_TITLE = 'bold ' + TITLE_FONT + 'px Arial, sans-serif';
  var FONT_Q = QUESTION_FONT + 'px Arial, sans-serif';
  var FONT_CAP = 'bold ' + (QUESTION_FONT - 8) + 'px Arial, sans-serif';

  function post(msg) { window.ReactNativeWebView.postMessage(JSON.stringify(msg)); }

  function wrapText(ctx, text, font, maxWidth) {
    ctx.font = font;
    var lines = [];
    var paras = String(text || '').split('\\n');
    for (var p = 0; p < paras.length; p++) {
      var words = paras[p].split(' ');
      var current = '';
      for (var w = 0; w < words.length; w++) {
        var trial = (current + ' ' + words[w]).trim();
        if (ctx.measureText(trial).width <= maxWidth) current = trial;
        else { if (current) lines.push(current); current = words[w]; }
      }
      if (current) lines.push(current);
    }
    return lines.length ? lines : [''];
  }

  function loadImage(src) {
    return new Promise(function (resolve) {
      if (!src) { resolve(null); return; }
      var img = new Image();
      img.onload = function () { resolve(img); };
      img.onerror = function () { resolve(null); };
      img.src = src;
    });
  }

  function renderTape(cfg) {
    var pictures = (cfg.pictures || []).filter(Boolean);
    return Promise.all(pictures.map(loadImage)).then(function (images) {
      var height = TAPE_HEIGHT;
      var bottom = height - TAPE_MARGIN;
      var textWidth = COLUMN_WIDTH - 2 * SIDE_MARGIN;
      var captionGap = 6, captionStep = 46;

      var probe = document.createElement('canvas').getContext('2d');
      var titleLines = wrapText(probe, cfg.title || 'Тест', FONT_TITLE, textWidth);
      var blocks = (cfg.questions || []).map(function (q) {
        return wrapText(probe, q, FONT_Q, textWidth);
      });

      var plan = [], x = SIDE_MARGIN, y = TAPE_MARGIN, lastColumnX = x;
      function newColumn() { x += COLUMN_WIDTH + COLUMN_GAP; y = TAPE_MARGIN; }

      for (var i = 0; i < titleLines.length; i++) {
        if (y + TITLE_STEP > bottom) newColumn();
        var lw = probe.measureText(titleLines[i]).width;
        plan.push(['title', x + (COLUMN_WIDTH - lw) / 2, y, titleLines[i]]);
        lastColumnX = x; y += TITLE_STEP;
      }
      y += 20;

      for (var b = 0; b < blocks.length; b++) {
        for (var li = 0; li < blocks[b].length; li++) {
          if (y + QUESTION_STEP > bottom) newColumn();
          plan.push(['q', x, y, blocks[b][li]]);
          lastColumnX = x; y += QUESTION_STEP;
        }
        y += 10;
      }

      var figureNo = 0;
      var maxPicH = bottom - TAPE_MARGIN - captionGap - captionStep;
      for (var pi = 0; pi < images.length; pi++) {
        var img = images[pi];
        if (!img) continue;
        var scale = Math.min(textWidth / img.width, maxPicH / img.height);
        var w = Math.max(1, Math.round(img.width * scale));
        var h = Math.max(1, Math.round(img.height * scale));
        var needed = h + captionGap + captionStep;
        if (y + needed > bottom && y > TAPE_MARGIN) newColumn();
        figureNo += 1;
        plan.push(['pic', x + (COLUMN_WIDTH - w) / 2, y, { img: img, w: w, h: h }]);
        y += h + captionGap;
        var caption = 'Рисунок ' + figureNo;
        probe.font = FONT_CAP;
        var cw = probe.measureText(caption).width;
        plan.push(['caption', x + (COLUMN_WIDTH - cw) / 2, y, caption]);
        y += captionStep + 8;
        lastColumnX = x;
      }

      var width = lastColumnX + COLUMN_WIDTH + SIDE_MARGIN;

      var base = document.createElement('canvas');
      base.width = width; base.height = height;
      var ctx = base.getContext('2d');
      ctx.fillStyle = '#ffffff';
      ctx.fillRect(0, 0, width, height);
      for (var k = 0; k < plan.length; k++) {
        var item = plan[k];
        if (item[0] === 'pic') {
          ctx.drawImage(item[3].img, item[1], item[2], item[3].w, item[3].h);
        } else {
          ctx.fillStyle = '#000000';
          ctx.font = item[0] === 'title' ? FONT_TITLE : item[0] === 'q' ? FONT_Q : FONT_CAP;
          ctx.fillText(item[3], item[1], item[2]);
        }
      }

      var out = document.createElement('canvas');
      out.width = height; out.height = width;
      var octx = out.getContext('2d');
      octx.fillStyle = '#ffffff';
      octx.fillRect(0, 0, out.width, out.height);
      octx.translate(out.width, 0);
      octx.rotate(Math.PI / 2);
      octx.drawImage(base, 0, 0);

      return out.toDataURL('image/png');
    });
  }

  function handle(raw) {
    var msg;
    try { msg = JSON.parse(raw); } catch (err) { return; }
    if (!msg || !msg.id) return;
    renderTape(msg)
      .then(function (dataUrl) { post({ type: 'rendered', id: msg.id, data: dataUrl }); })
      .catch(function (err) {
        post({ type: 'error', id: msg.id, message: String(err && err.message || err) });
      });
  }

  document.addEventListener('message', function (e) { handle(e.data); });
  window.addEventListener('message', function (e) { handle(e.data); });

  post({ type: 'ready' });
})();
</script></body></html>`;
