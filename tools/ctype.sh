#!/bin/bash
# ctype.sh TEXT: type TEXT on the UNICOS console (tmux -L priv, window uni:1) one key at a time, then Enter.
T="tmux -L priv"; s="$1"
for ((i=0;i<${#s};i++)); do c="${s:$i:1}"; [ "$c" = ";" ] && c="\;"; $T send-keys -t uni:1 -l -- "$c"; sleep 0.12; done
$T send-keys -t uni:1 Enter
