#include "module_abi.h"
/* Lower ray count, same ECM frame and palette, same native ABI. */
void entry(const mb_services *api,mb_call *call){
 api->step(call->keys,call->dt_ms);
 api->render(call->frame,2);
}
