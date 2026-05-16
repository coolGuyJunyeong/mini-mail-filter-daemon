# Mini-mail-filter-daemon

리눅스 환경에서 동작하는 간단한 메일 큐 필터링 데몬입니다.
클라이언트가 큐 디렉토리에 적재한 JSON 형식의 메일을 데몬이
inotify 기반으로 감지하여 유효성 검사 및 스팸 필터링을 수행 한 뒤
결과에 따라 정상/스팸 디렉토리로 분류 및 이동 시킵니다.
스팸 판정 로직은 공유 라이브러리 형태의 플러그인 으로 분리되어 있어
데몬을 재시작 하지 않고 SIGHUP 시그널 만으로 교체 할 수 있습니다.

## 아키텍처

```
 ┌─────────────┐   ① mail.json (atomic rename)   ┌────────────────┐
 │ test_client │ ──────────────────────────────▶ │   queue/       │
 └─────────────┘                                 └────────┬───────┘
                                                          │ ② inotify (IN_CREATE | IN_MOVED_TO)
                                                          ▼
                                                  ┌──────────────┐
                                                  │ mail daemon  │
                                                  │  (./bin/test)│
                                                  └──┬────────┬──┘
                                                     │        │
                          ③ check_mail_validation()  │        │  ④ plugin_is_spam()  ── dlopen ──▶ plugin/libplugin.so
                                                     │        │
                                       ┌─────────────┘        └─────────────┐
                                       ▼                                    ▼
                                 ┌──────────┐                         ┌──────────┐
                                 │delivered/│                         │  spam/   │
                                 └──────────┘                         └──────────┘
```

- 데몬은 inotify 이벤트로 새 파일을 감지 → JSON 파싱 및 이메일 형식 검사 → 플러그인의 스팸 판정 로직 호출 → 스팸 여부에 따라 메일을 delivered 또는 spam 으로 이동
- SIGHUP 수신 시 conf/plugin.conf를 다시 읽어 dlclose → dlopen 으로 플러그인 교체

## 디렉토리 구조

```
.
├── build.sh             # 빌드 스크립트
├── bin/                 # 실행 바이너리 (test, test_client)
├── conf/
│   └── plugin.conf      # 로드할 플러그인 파일명 (1줄)
├── include/             # 공개 헤더
├── src/                 # 데몬 소스
│   ├── main.c
│   ├── become_daemon.c
│   ├── set_unix_signal.c
│   ├── watch_queue_dir.c
│   ├── check_mail_validation.c
│   └── dynamic_plugin_load.c
├── plugin/              # 동적 로딩 대상 (.so)
│   └── libplugin.so
├── test_client/         # 메일 enqueue용 CLI 클라이언트
│   └── test_client.c
├── queue/               # 입력 큐 (inotify 감시 대상)
├── delivered/           # 정상 메일 도착
├── spam/                # 스팸 분류
└── log/
    └── log              # 데몬 로그 (현재는 매 기동마다 truncate)
```

## 의존성

- OS : Linux
- Compiler : gcc
- 외부 라이브러리 : json-c
- 빌드 도구 : pkg-config

### 외부 라이브러리 설치 예시 (json-c)

RHEL / Rocky / Fedora

```bash
sudo dnf install gcc json-c-devel pkgconf
```

Debian / Ubuntu

```bash
sudo apt install build-essential libjson-c-dev pkg-config
```

## 빌드

```bash
./build.sh
```

성공 시 다음 두 바이너리가 생성됩니다.

- `bin/test` — 메일 필터 데몬
- `bin/test_client` — 큐에 메일을 적재하는 CLI

> 플러그인(`plugin/libplugin.so`)은 본 저장소에 사전 빌드본이 포함되어 있습니다.

## 실행

- 데몬 실행 : `./start_daemon.sh`
- 테스트 클라이언트 실행 : `./start_client.sh`

## 로그

데몬 프로세스의 로그는 `log/log` 에 기록됩니다.

```bash
tail -f log/log
```

## 메일 송신 테스트 (클라이언트)

```text
./start_client.sh
to: alice@example.com
from: bob@example.com
subject: hello
content (end with a single '.' on a line):
Hi Alice,
This is a test.
.
mail queued : ./queue/hello.mail
```

## 플러그인 핫 리로드

`conf/plugin.conf` 의 플러그인 파일명을 교체한 뒤

```bash
./plugin_reload.sh
```

또는

```bash
kill -SIGHUP $(pgrep -f bin/test)
```

## 데몬 종료

```bash
./stop.sh
```

## 시그널

- `SIGHUP` : conf/plugin.conf 재로딩 후 플러그인 hot swap
- `SIGTERM` : 현재 처리 중인 메일 마무리 후 graceful shutdown
