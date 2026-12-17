/* Compile-time draft contract checks, not firmware implementation tests. */
#include <assert.h>
#include <string.h>
#include "accelerator_ext_draft.h"
_Static_assert(offsetof(acx_services,legacy)==0,"legacy prefix starts at zero");
_Static_assert(offsetof(acx_services,query)==sizeof(ac_services),"no prefix changes");
_Static_assert(sizeof(acx_surface_desc)==32,"fixed-width surface descriptor");
_Static_assert(sizeof(acx_present)==64,"fixed-width presentation descriptor");
_Static_assert(sizeof(acx_video_mode)==92,"mode descriptor with visible rectangle");
static const void *query(uint32_t id,uint32_t major,uint32_t *bytes) {
    (void)id;(void)major;*bytes=0;return 0;
}
int main(void) {
    ac_services old={0};old.abi=2;old.size=sizeof(old);
    assert(!acx_services_available(&old));
    assert(!acx_services_available(0));
    acx_services extended;memset(&extended,0,sizeof(extended));
    extended.legacy.abi=2;extended.legacy.size=sizeof(extended);extended.query=query;
    assert(acx_services_available(&extended.legacy)==&extended);
    extended.legacy.size=sizeof(extended)-1;
    assert(!acx_services_available(&extended.legacy));
    extended.legacy.size=sizeof(extended);extended.legacy.abi=3;
    assert(!acx_services_available(&extended.legacy));
    return 0;
}
