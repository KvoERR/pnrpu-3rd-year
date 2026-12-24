#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef struct { const char *tag; const char *val; } V;
static V mkval(const char *s) { V r = {"span", s}; return r; }
V v_name = {"span", ""};
V v_gender = {"span", ""};
V v_years = {"span", ""};
V v_age = {"span", ""};
static void hf_age_func(V v_years) {
v_years.tag = "qua";
v_age.tag = "h1"; v_age.val = "";
if (atoi(v_years.val) > 18) {
v_age.val = "old";
} else {
v_age.val = "young";
}
printf("<%s>%s</%s>\n", v_age.tag, v_age.val, v_age.tag);
}

int main(void) {
printf("<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"UTF-8\">\n<title>Generated</title>\n</head>\n<body>\n");
v_name.tag = "h1"; v_name.val = "kostyan";
v_gender.tag = "p"; v_gender.val = "male";
v_years.tag = "qua"; v_years.val = "20";
printf("<div>\n");
printf("<div>\n");
printf("<%s>%s</%s>\n", v_name.tag, v_name.val, v_name.tag);
printf("<%s>%s</%s>\n", v_gender.tag, v_gender.val, v_gender.tag);
printf("</div>\n");
printf("<%s>%s</%s>\n", v_years.tag, v_years.val, v_years.tag);
printf("</div>\n");
hf_age_func(v_years);
printf("</body>\n</html>\n");
return 0;
}
