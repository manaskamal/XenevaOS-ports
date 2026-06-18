.global _fastcpy
_fastcpy:
     cbz x2, .done
.loop:
     ldrb w3, [x1],#1
     strb w3, [x0], #1
     subs x2,x2,#1
     b.ne .loop
.done:
     dmb sy
     ret