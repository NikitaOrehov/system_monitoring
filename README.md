# System monitoring

Веб-приложение для мониторинга загрузки ресурсов ПК в реальном времени, написанное на C++ (backend) и TypeScript (frontend).  
Интерфейс отображается в браузере и динамически обновляет данные о процессоре, памяти и процессах, подобно утилитам `top`/`htop`.

## Используемые технологии

- **Backend**:
  - C++17
  - [cpp-httplib](https://github.com/yhirose/cpp-httplib) – лёгкий HTTP-сервер (header-only)
  - [nlohmann/json](https://github.com/nlohmann/json) – работа с JSON (header-only)
  - Сборка: CMake, GCC (или Clang)
- **Frontend**:
  - HTML5, CSS3 (Grid, Flexbox)
  - TypeScript (компилируется в JavaScript)
  - Взаимодействие: периодический опрос (`fetch`) каждые 1 секунду

## Требования

- ОС: Linux (протестировано на Ubuntu 22.04.5 LTS)
- Компилятор с поддержкой C++17 (GCC >= 8, Clang >= 7)
- CMake >= 3.20
- Node.js и npm (для компиляции TypeScript)

## Сборка

 - git clone https://github.com/NikitaOrehov/system_monitoring.git
 - cd system_monitoring
 - cd backend
 - mkdir -p build && cd build
 - cmake .. && make -j$(nproc)
 - cd ../..

 - cd frontend
 - sudo npm install -g typescript
 - tsc -p tsconfig.json
 - cp index.html styles.css dist/
 - cd ..

## Запуск
 - cd backend
 - ./build/server

Откройте браузер и перейдите по адресу: http://localhost:8080
Для завершения работы нажмите Ctrl + C