#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "optimizer.h"

static int is_number(const char *s) {
    if (!s || !*s) return 0;
    int i = 0;
    if (s[0] == '-') i = 1;
    int has_digit = 0;
    for (; s[i]; i++) {
        if (isdigit((unsigned char)s[i])) has_digit = 1;
        else if (s[i] != '.') return 0;
    }
    return has_digit;
}

static TACInstr *fold_constants(TACInstr *head) {
    for (TACInstr *i = head; i; i = i->next) {
        if (!i->result || !i->arg1 || !i->arg2) continue;
        if (!is_number(i->arg1) || !is_number(i->arg2)) continue;

        double a = atof(i->arg1), b = atof(i->arg2), result;
        int is_arith = 1;

        if (!strcmp(i->op, "+")) result = a + b;
        else if (!strcmp(i->op, "-")) result = a - b;
        else if (!strcmp(i->op, "*")) result = a * b;
        else if (!strcmp(i->op, "/")) { if (b == 0) continue; result = a / b; }
        else if (!strcmp(i->op, "%")) { if ((int)b == 0) continue; result = (int)a % (int)b; }
        else { is_arith = 0; result = 0; }

        if (!is_arith) continue;

        char buf[64];
        if (result == (long)result) snprintf(buf, sizeof(buf), "%ld", (long)result);
        else snprintf(buf, sizeof(buf), "%g", result);

        i->op = strdup("=");
        i->arg1 = strdup(buf);
        i->arg2 = NULL;
    }
    return head;
}

static int is_temp(const char *name) {
    return name && name[0] == 't' && isdigit((unsigned char)name[1]);
}

static TACInstr *eliminate_dead_code(TACInstr *head) {
    TACInstr dummy; dummy.next = head;
    TACInstr *prev = &dummy;
    TACInstr *cur = head;

    while (cur) {
        int removable = cur->result && is_temp(cur->result) &&
            (!strcmp(cur->op, "=") || !strcmp(cur->op, "!") || !strcmp(cur->op, "uminus") ||
             !strcmp(cur->op, "+") || !strcmp(cur->op, "-") || !strcmp(cur->op, "*") ||
             !strcmp(cur->op, "/") || !strcmp(cur->op, "%") ||
             !strcmp(cur->op, "<") || !strcmp(cur->op, ">") || !strcmp(cur->op, "<=") ||
             !strcmp(cur->op, ">=") || !strcmp(cur->op, "==") || !strcmp(cur->op, "!="));

        if (removable) {
            int used = 0;
            for (TACInstr *j = head; j; j = j->next) {
                if (j == cur) continue;
                if ((j->arg1 && !strcmp(j->arg1, cur->result)) ||
                    (j->arg2 && !strcmp(j->arg2, cur->result))) { used = 1; break; }
            }
            if (!used) { prev->next = cur->next; cur = cur->next; continue; }
        }
        prev = cur; cur = cur->next;
    }
    return dummy.next;
}

TACInstr *optimize_tac(TACInstr *head) {
    head = fold_constants(head);
    head = eliminate_dead_code(head);
    return head;
}