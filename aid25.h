#ifndef AGENT_ID_MOBILE25_H
#define AGENT_ID_MOBILE25_H
#ifdef __cplusplus
extern "C" {
#endif
/* UTF-8. One handle per permitted editing scope, one serial executor.
 * Callers verify the bundled asset manifest before opening, gate private
 * fields before extracting text, and discard stale async results. */
void *aid25_open(const char *root);
void aid25_close(void *handle);
void aid25_reset(void *handle);
/* tap = confirmed user selection only. step = other accepted word. */
int aid25_tap(void *handle,const char *pin,const char *word,const char *left);
void aid25_step(void *handle);
int aid25_undo(void *handle);
/* On 1, output a possible manual third candidate, never a commit. */
int aid25_hint(void *handle,const char *pin,const char *left,char out[16]);
#ifdef __cplusplus
}
#endif
#endif
