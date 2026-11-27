# qt_quick3d

Тактическое десктопное приложение на Qt Quick 3D для просмотра 3D-моделей,
отображения карты (WebEngine) и обмена данными с сервером по gRPC.

Целевая платформа — Astra Linux. UI выполнен в стиле «desert ops»
(тёмная палитра, тактические рамки/скобки, статус-бар).

## Стек и зависимости

- **Qt 5.15.2** (`quick`, `quick3d`, `network`, `webengine`, `webenginewidgets`, `core`)
- **gRPC** (`grpc++`, `grpc`) и **protobuf** (runtime + `protoc`/`grpc_cpp_plugin` для генерации)
- OpenSSL (`ssl`, `crypto`), `pthread`, `dl`
- GCC с поддержкой C++17

> В `qt_quick3d.pro` жёстко зафиксирована версия Qt 5.15.2.

## Сборка

