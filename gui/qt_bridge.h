#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*StartCallback)(char *, int, char *, char *, char *, int);

void ui_init(void);
void ui_add_algorithm(const char *label);
void ui_set_start_callback(StartCallback callback);
void ui_error(const char *message);
void ui_start(const char *program, const char *const *args, int count);
int ui_exec(void);

#ifdef __cplusplus
}
#endif
