#!/bin/bash

if ! pgrep -x "test" > /dev/null; then
    echo "실행 중인 test 프로세스가 없습니다"
    exit 0
fi

pkill -x "test"
echo "test 프로세스를 종료했습니다"
