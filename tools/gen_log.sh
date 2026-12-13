#!/usr/bin/env bash

set -euo pipefail

target="${1:-tmp/live.log}"
delay="${2:-1}"

ips=("192.168.0.11" "10.0.3.7" "203.0.113.42" "198.51.100.9")
paths=("/index.html" "/api/orders" "/api/report" "/static/app.css" "/admin" "/.env" "/about")
codes=(200 200 200 201 404 403 500 503)
methods=("GET" "GET" "GET" "POST")

mkdir -p "$(dirname "$target")"
: > "$target"
echo "[генератор] журнал: $target, интервал: ${delay} с. Ctrl+C — выход."

while true; do
    ip=${ips[$RANDOM % ${#ips[@]}]}
    path=${paths[$RANDOM % ${#paths[@]}]}
    code=${codes[$RANDOM % ${#codes[@]}]}
    method=${methods[$RANDOM % ${#methods[@]}]}
    stamp=$(date "+%d/%b/%Y:%H:%M:%S %z")
    printf '%s - - [%s] "%s %s HTTP/1.1" %s %s\n' \
        "$ip" "$stamp" "$method" "$path" "$code" "$((RANDOM % 5000))" >> "$target"
    sleep "$delay"
done
