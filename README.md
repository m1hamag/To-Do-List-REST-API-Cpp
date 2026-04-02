# To-Do List REST API (C++ Backend)

## Overview
Легковесный, потокобезопасный REST API для управления списком задач (To-Do list), написанный на C++20. Clean Architecture, паттерн Repository, Dependency Injection, потокобезопасность и маршрутизацию HTTP-запросов (Routing).

## Features
* **Full CRUD Operations:** Поддержка всех базовых операций — создание, чтение, обновление и удаление задач.
* **Thread-Safe In-Memory Storage:** Хранилище в оперативной памяти с защитой от гонки данных при одновременных HTTP-запросах с помощью `std::mutex`.
* **Clean Architecture:** Строгое разделение ответственности между моделями данных (Domain Models), доступом к данным (Repository) и обработкой сети (Controller).
* **Header-only Dependencies:** Используются библиотеки, состоящие только из заголовочных файлов, что делает сборку проекта максимально простой.

## Tech Stack
* **Язык:** C++20
* **HTTP-сервер:** [cpp-httplib](https://github.com/yhirose/cpp-httplib)
* **Парсинг JSON:** [nlohmann/json](https://github.com/nlohmann/json)
* **Система сборки:** CMake

## Prerequisites
* Компилятор с поддержкой C++20 (GCC 10+, Clang 10+, или MSVC 19.29+ / MinGW для Windows)
* CMake (версия 3.10+)

## Инструкция по сборке и запуску

### Через IDE
1. Откройте папку с проектом в своей IDE.
2. Убедитесь, что CMake загрузился и сконфигурировал проект.
3. Соберите и запустите исполняемый файл `todo_server`.

### Через терминал (Windows / PowerShell)
```powershell
mkdir build
cd build
cmake ..
cmake --build .
./todo_server.exe