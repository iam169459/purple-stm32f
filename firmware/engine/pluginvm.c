#include "pluginvm.h"
#include <string.h>

#define MAX_LABELS 16
#define LABEL_NAME_CAP 16
#define CMD_CAP 96
#define MAX_ARGS 6

typedef struct {
    char name[LABEL_NAME_CAP];
    int line;
} Label;

typedef struct {
    const char* cur;
    const char* end;
} Lexer;

static int is_space(char c) { return c == ' ' || c == '\t'; }

static void next_line(Lexer* lx) {
    const char* p = lx->cur;
    while (p < lx->end && *p != '\n') p++;
    lx->cur = (p < lx->end) ? p + 1 : lx->end;
}

static int get_line(Lexer* lx, char* out) {
    if (lx->cur >= lx->end) return 0;
    const char* p = lx->cur;
    while (p < lx->end && *p != '\n') p++;
    unsigned n = (unsigned)(p - lx->cur);
    if (n >= CMD_CAP) n = CMD_CAP - 1;
    memcpy(out, lx->cur, n);
    out[n] = 0;
    for (unsigned i = 0; i < n; i++) if (out[i] == '\r' || out[i] == '\t') out[i] = ' ';
    next_line(lx);
    return 1;
}

static char* trim(char* s) {
    while (*s && is_space(*s)) s++;
    char* e = s + strlen(s);
    while (e > s && is_space(e[-1])) *--e = 0;
    return s;
}

static char* skip_ws(char* s) { while (*s && is_space(*s)) s++; return s; }

static int tokenize(char* s, char* argv[], int max) {
    int argc = 0;
    s = skip_ws(s);
    while (*s && argc < max) {
        if (*s == '"') {
            s++;
            argv[argc++] = s;
            while (*s && *s != '"') s++;
            if (*s) *s++ = 0;
        } else {
            argv[argc++] = s;
            while (*s && !is_space(*s)) s++;
            if (*s) *s++ = 0;
        }
        s = skip_ws(s);
    }
    return argc;
}

static int parse_int(const char* s) {
    int v = 0, neg = 0;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

static int parse_pin(const char* s, int* port, int* pin) {
    if (s[0] < 'A' || s[0] > 'C') return 0;
    if (s[1] < '0' || s[1] > '9') return 0;
    *port = s[0] - 'A';
    *pin = 0;
    for (const char* p = s + 1; *p; p++) {
        if (*p < '0' || *p > '9') return 0;
        *pin = *pin * 10 + (*p - '0');
    }
    return *pin <= 15;
}

static void set_err(char* err, int cap, const char* msg) {
    if (cap > 0) {
        strncpy(err, msg, (size_t)cap - 1);
        err[cap - 1] = 0;
    }
}

static int scan_labels(char* script, Label* labels, int* count, char* err, int err_cap) {
    Lexer lx = { script, script + strlen(script) };
    char line[CMD_CAP];
    char* argv[3];
    int i = 0, n = 0;
    while (get_line(&lx, line)) {
        char* s = trim(line);
        if (!*s || *s == '#') { i++; continue; }
        int argc = tokenize(s, argv, 3);
        if (argc == 2 && !strcmp(argv[0], "label")) {
            if (n >= MAX_LABELS) { set_err(err, err_cap, "too many labels"); return 0; }
            if (!*argv[1] || strlen(argv[1]) >= LABEL_NAME_CAP) { set_err(err, err_cap, "bad label"); return 0; }
            strncpy(labels[n].name, argv[1], LABEL_NAME_CAP - 1);
            labels[n].name[LABEL_NAME_CAP - 1] = 0;
            labels[n].line = i + 1;
            n++;
        } else if (argc > 0 && strlen(s) > 1 && s[strlen(s) - 1] == ':') {
            if (n >= MAX_LABELS) { set_err(err, err_cap, "too many labels"); return 0; }
            s[strlen(s) - 1] = 0;
            s = trim(s);
            if (!*s || strlen(s) >= LABEL_NAME_CAP) { set_err(err, err_cap, "bad label"); return 0; }
            strncpy(labels[n].name, s, LABEL_NAME_CAP - 1);
            labels[n].name[LABEL_NAME_CAP - 1] = 0;
            labels[n].line = i + 1;
            n++;
        }
        i++;
    }
    *count = n;
    return 1;
}

int pluginvm_exec(char* script, const PluginVmHooks* hooks, char* err, int err_cap) {
    Label labels[MAX_LABELS];
    int label_count = 0;
    set_err(err, err_cap, "");
    if (!scan_labels(script, labels, &label_count, err, err_cap)) return -1;

    Lexer lx = { script, script + strlen(script) };
    char line[CMD_CAP];
    char* argv[MAX_ARGS];
    int r0 = 0;

    while (get_line(&lx, line)) {
        char* s = trim(line);
        if (!*s || *s == '#') continue;
        unsigned len = strlen(s);
        if (len > 1 && s[len - 1] == ':') continue;
        int argc = tokenize(s, argv, MAX_ARGS);
        if (argc == 0) continue;
        const char* cmd = argv[0];
        if (!strcmp(cmd, "label") && argc == 2) continue;

        if (!strcmp(cmd, "end")) return 0;

        if (!strcmp(cmd, "clear") && argc == 1) { hooks->clear(); continue; }
        if (!strcmp(cmd, "flush") && argc == 1) { hooks->flush(); continue; }
        if (!strcmp(cmd, "backlight") && argc == 2) { hooks->backlight(argv[1][0] != '0'); continue; }
        if (!strcmp(cmd, "text") && argc == 4) { hooks->text(parse_int(argv[1]), parse_int(argv[2]), argv[3]); continue; }
        if (!strcmp(cmd, "pixel") && argc == 3) { hooks->pixel(parse_int(argv[1]), parse_int(argv[2])); continue; }
        if (!strcmp(cmd, "rect") && argc == 5) { hooks->rect(parse_int(argv[1]), parse_int(argv[2]), parse_int(argv[3]), parse_int(argv[4])); continue; }
        if (!strcmp(cmd, "line") && argc == 5) { hooks->line(parse_int(argv[1]), parse_int(argv[2]), parse_int(argv[3]), parse_int(argv[4])); continue; }

        if (!strcmp(cmd, "delay") && argc == 2) {
            int total = parse_int(argv[1]);
            while (total > 0) {
                int step = total > 10 ? 10 : total;
                hooks->delay(step);
                total -= step;
                if (hooks->aborted && hooks->aborted()) return -2;
            }
            continue;
        }

        if (!strcmp(cmd, "gpio_write") && argc == 3) {
            int port, pin;
            if (!parse_pin(argv[1], &port, &pin)) { set_err(err, err_cap, "bad pin"); return -1; }
            hooks->gpio_write(port, pin, argv[2][0] != '0');
            continue;
        }
        if (!strcmp(cmd, "gpio_read") && argc == 2) {
            int port, pin;
            if (!parse_pin(argv[1], &port, &pin)) { set_err(err, err_cap, "bad pin"); return -1; }
            r0 = hooks->gpio_read(port, pin);
            continue;
        }
        if (!strcmp(cmd, "if") && argc == 6 && !strcmp(argv[1], "$r") &&
            !strcmp(argv[4], "goto")) {
            int cond = 0;
            if (!strcmp(argv[2], "==")) cond = (r0 == parse_int(argv[3]));
            else if (!strcmp(argv[2], "!=")) cond = (r0 != parse_int(argv[3]));
            else { set_err(err, err_cap, "bad if"); return -1; }
            if (cond) {
                int target = -1;
                for (int i = 0; i < label_count; i++) {
                    if (!strcmp(labels[i].name, argv[5])) { target = labels[i].line; break; }
                }
                if (target < 0) { set_err(err, err_cap, "unknown label"); return -1; }
                lx.cur = script;
                for (int i = 0; i < target; i++) next_line(&lx);
            }
            continue;
        }

        if (!strcmp(cmd, "goto") && argc == 2) {
            int target = -1;
            for (int i = 0; i < label_count; i++) {
                if (!strcmp(labels[i].name, argv[1])) { target = labels[i].line; break; }
            }
            if (target < 0) { set_err(err, err_cap, "unknown label"); return -1; }
            lx.cur = script;
            for (int i = 0; i < target; i++) next_line(&lx);
            continue;
        }

        set_err(err, err_cap, "bad command");
        return -1;
    }
    return 0;
}
