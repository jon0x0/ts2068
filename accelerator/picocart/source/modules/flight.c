#include "module_abi.h"
/* Replace this function with other bounded processing work. No main(),
 * interrupts, bus access or runtime initialization. */
void entry(const mb_services *api,mb_call *call){
 api->step(call->keys,call->dt_ms);
 api->render(call->frame,call->quality);
}
