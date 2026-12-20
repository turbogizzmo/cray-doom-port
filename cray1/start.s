**
*  start.s - bare-metal start for ACK C code on a CRAY-1 (no COS). CRAY port of Doom, test only.
*  Sets the stack and heap pointers ACK's code expects (A7 stack, A6 local base, A5 heap),
*  calls main(0, 0, 0), stores main's result in word O'20027 and stops in a one-word loop.
*  Words O'20000-O'20027 (relative to the base address) are the test's results.
*
          ext      @main
text:   section code
%%start:  =        *
          start    %%start
          a7       O'1000000      ; stack grows down from word 256K
          a6       a7
          a5       O'400000       ; heap from word 128K (not used by the test)
          s1       0
          a7       a7-1
          ,a7      s1             ; envp
          a7       a7-1
          ,a7      s1             ; argv
          a7       a7-1
          ,a7      s1             ; argc
          r        @main
          a1       O'20027
          ,a1      s7             ; main's result
halt:     j        halt

data:     section data
*  Words ACK's run-time code refers to (as in plat/cos/boot.s)
          entry    @ignmask
@ignmask: =        o.*
          bssz     1
          entry    @trphand
@trphand: =        w.*
          bssz     1
          entry    @errno
@errno:   =        o.*
          bssz     1
          end
