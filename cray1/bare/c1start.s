**
*  c1start.s - bare-metal start for Doom on a CRAY-1 (no COS). CRAY port of Doom.
*  mkc1doom.py puts the heap start (word O'10) and the stack top (word O'11) in the
*  image; both are word addresses relative to the base address. ACK's code keeps the
*  stack pointer in A7, the local base in A6 and the heap pointer in A5.
*  c1main() (c1lib.c) reads the command line, calls main() and never returns.
*
          ext      @c1main
text:   section code
%%start:  =        *
          start    %%start
          s1       O'11,
          a7       s1
          a6       a7
          s1       O'10,
          a5       s1
          r        @c1main
halt:     j        halt

**
*  c1halt() - stop: a one-word loop. cray1_run goes on until it is killed.
*
          entry    @c1halt
@c1halt:  j        @c1halt

**
*  c1heap() - the heap pointer (A5), a word address: how far malloc has reached.
*
          entry    @c1heap
@c1heap:  bss      0
          s7       a5
          j        b00

**
*  c1chout(first, limit) - send memory words first..limit-1 (absolute word addresses)
*  out on channel 3 and wait for the channel's interrupt, then clear it.
*
          entry    @c1chout
@c1chout: bss      0
          s1       ,a7
          s2       1,a7
          a1       s1
          a2       s2
          a3       3
          cl,a3    a2
          ca,a3    a1
1:
          a4       ci
          a0       a4-a3
          jan      1b
          ci,a3
          j        b00

**
*  %%trp - ACK's run-time traps (range, stack, divide by zero...) come here with the
*  trap number in S1. There is no system to report to: c1trap(number) records it and stops.
*
          ext      @c1trap
          entry    %%trp
%%trp:    bss      0
          a7       a7-1
          ,a7      s1
          r        @c1trap
          j        @c1halt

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
          entry    hol0
hol0:     =        w.*
          bssz     8
          end
