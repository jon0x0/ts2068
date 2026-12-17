#ifndef ACCELERATOR_EXT_DRAFT_H
#define ACCELERATOR_EXT_DRAFT_H
/* Optional ACX interfaces and wire session: draft only; no runtime support yet. */
#include "accelerator_ext.h"
/* Immutable assets use integer package IDs, not arbitrary filesystem paths. */
typedef struct {
 uint32_t size,flags; uint64_t bytes; uint32_t preferred_read_bytes,reserved;
} acx_asset_info;
typedef struct {
 acx_table base;
 acx_result (*open)(void *,uint32_t package_asset_id,acx_handle *,acx_asset_info *);
 acx_result (*read)(void *,acx_handle,uint64_t offset,void *,uint32_t bytes,acx_ticket *);
 acx_result (*close)(void *,acx_handle);
} acx_assets_v1;
enum { ACX_INDEX1=1,ACX_INDEX2=2,ACX_INDEX4=3,ACX_INDEX8=4,
 ACX_RGB332=5,ACX_RGB565_LE=6,ACX_INDEX16_LE=7,ACX_ECM=8 };
enum { ACX_SURFACE_HOST=1u,ACX_SURFACE_DEVICE=2u,ACX_PRESENT_ATOMIC=4u,
 ACX_PALETTE_ATOMIC=8u,ACX_ROTATION=16u,ACX_RASTER_PALETTE=32u };
typedef struct { int32_t x,y; uint32_t width,height; } acx_rect;
typedef struct {
 uint32_t size,endpoint_id,mode_id,flags;
 uint32_t width,height,format,palette_entries;
 acx_rect visible;
 uint32_t palette_rgb_bits; /* R bits 0..7, G 8..15, B 16..23; high byte zero */
 uint32_t refresh_num,refresh_den,pixel_aspect_num,pixel_aspect_den;
 uint32_t max_pages,max_upload_bytes,command_mask,rotation_mask;
 uint32_t estimated_upload_bytes_per_s,measurement_flags;
} acx_video_mode;
typedef struct {
 uint32_t size,width,height,format,stride_bytes,flags,pool_id,reserved;
} acx_surface_desc;
typedef struct {
 uint32_t size,endpoint_id,mode_id,surface;
 acx_rect source,destination;
 uint32_t rotation,scale_policy,flags,reserved;
} acx_present;
typedef struct {
 acx_table base;
 acx_result (*mode)(void *,uint32_t endpoint_index,uint32_t mode_index,acx_video_mode *);
 acx_result (*create_surface)(void *,const acx_surface_desc *,acx_handle *);
 acx_result (*destroy_surface)(void *,acx_handle);
 acx_result (*begin)(void *,uint32_t endpoint_id,uint32_t generation,acx_handle *transaction);
 acx_result (*upload)(void *,acx_handle transaction,acx_handle surface,const acx_rect *,
     uint32_t source_stride,const void *,uint32_t bytes);
 acx_result (*palette)(void *,acx_handle transaction,uint32_t first,uint32_t count,
     const uint8_t *rgb888,uint32_t bytes);
 acx_result (*present)(void *,acx_handle transaction,const acx_present *);
 acx_result (*commit)(void *,acx_handle transaction,acx_ticket *);
 acx_result (*abort)(void *,acx_handle transaction);
} acx_video_v1;
/* Optional DRAW commands and storage/audio/input tables are specified in the RFC;
 * their C tables will be frozen with their first implementation. */
typedef struct {
 uint32_t size,format,sample_rate,channels,capacity_frames,flags;
} acx_audio_desc;
typedef struct {
 acx_table base;
 acx_result (*open)(void *,const acx_audio_desc *,acx_handle *);
 acx_result (*queued)(void *,acx_handle,uint32_t *frames,uint64_t *played_frames);
 acx_result (*write)(void *,acx_handle,uint64_t first_frame,const void *,uint32_t frames,
     uint32_t bytes,acx_ticket *);
 acx_result (*close)(void *,acx_handle);
} acx_audio_v1;
typedef struct {
 uint32_t size,device_id,type,code; int32_t value; uint32_t flags;
 uint64_t host_time_us;
} acx_input_event;
typedef struct {
 acx_table base;
 acx_result (*events)(void *,acx_input_event *,uint32_t capacity,uint32_t *count);
 acx_result (*snapshot)(void *,uint32_t device_id,void *,uint32_t capacity,uint32_t *bytes);
} acx_input_v1;
/* Little-endian wire layout; serialize fields explicitly, never memcpy native
 * descriptors or pointers. CRC-32/ISO-HDLC covers header (crc=0) and payload. */
typedef struct {
 uint8_t magic[4]; /* ACX1 */
 uint16_t major,header_bytes;
 uint32_t session,sequence,transaction;
 uint16_t type,flags;
 uint32_t offset,total_bytes,payload_bytes,crc32,reserved[2];
} acx_wire_header;
_Static_assert(sizeof(acx_wire_header)==48,"wire header layout");
_Static_assert(offsetof(acx_wire_header,crc32)==36,"wire checksum offset");
#if UINTPTR_MAX==0xffffffffu
_Static_assert(offsetof(acx_services,query)==64,"preserve ABI-2 service prefix");
_Static_assert(sizeof(acx_services)==68,"extended discovery table");
_Static_assert(sizeof(acx_table)==12,"table prefix layout");
#endif
#endif
