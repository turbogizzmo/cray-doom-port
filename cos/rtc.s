**
*  crayrtc - CRAY port of Doom: read the real-time clock (one count per clock period)
*  long crayrtc(void);   result in S7, as ACK returns integers
*
text:    section   code
         entry     @crayrtc
@crayrtc: bss      0
         s7        rt
         j         b00
