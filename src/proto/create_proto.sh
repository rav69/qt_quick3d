#!/bin/bash
# Тонкая обёртка: генерация из единого источника ../../../proto/protocol.proto
exec "$(cd "$(dirname "$0")/../../.." && pwd)/proto/create_proto.sh" "$@"
