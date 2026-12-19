.syntax unified
.thumb
.cpu cortex-m33
.fpu fpv5-sp-d16
.global ji_swap
.type ji_swap,%function
.thumb_func
ji_swap:
 push {r3-r11,lr}
 vpush {s16-s31}
 str sp,[r0]
 mov sp,r1
 vpop {s16-s31}
 pop {r3-r11,pc}
.size ji_swap,.-ji_swap
