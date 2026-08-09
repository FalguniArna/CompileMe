#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H
/* Strips #include/#define-style lines and expands simple macros.
   Returns the path to a cleaned temp file (caller doesn't need to free it for this project's lifetime). */
char *preprocess_file(const char *path);
#endif