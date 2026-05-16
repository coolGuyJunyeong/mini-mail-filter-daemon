#!/bin/bash

PROJECT_ROOT="$(cd "$(dirname "$0")" && pwd)"

if pgrep -x "test" > /dev/null; then
    echo "test 프로세스가 이미 실행 중입니다 (PID: $(pgrep -x test))"
    exit 1
fi

cd "$PROJECT_ROOT/bin" || exit 1
./test
