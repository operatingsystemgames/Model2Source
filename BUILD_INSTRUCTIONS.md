# Model2Source C++ - Инструкции по сборке

## Требования

Для сборки проекта вам потребуются:

1. **Компилятор C++17**: g++, clang++ или MSVC
2. **CMake** (рекомендуется) или Make
3. **Библиотеки**:
   - Assimp (для импорта 3D моделей)
   - GLM (для математических операций)
   - OpenGL (для графических операций)

## Установка зависимостей

### Windows, Linux, macOS

**Внимание!** Этот проект теперь включает встроенные зависимости:

- **Assimp**: Включен в проект (`external/assimp`)
- **GLM**: Включен в проект (`src/include/glm`)
- **OpenGL**: Обычно уже установлен в системе

### Дополнительные зависимости (опционально)

Если вы хотите использовать внешние версии библиотек:

#### Windows (с использованием vcpkg)

```bash
# Установите vcpkg
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.bat
./vcpkg integrate install

# Установите зависимости
./vcpkg install assimp:x64-windows
```

#### Linux (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install build-essential cmake libassimp-dev libglm-dev libopengl-dev
```

#### macOS (с использованием Homebrew)

```bash
brew install cmake assimp
```

## Сборка с использованием CMake

```bash
# Создайте директорию для сборки
mkdir build
cd build

# Сгенерируйте проектные файлы
cmake ..

# Соберите проект
cmake --build .
```

## Сборка с использованием Makefile

```bash
# Просто выполните
make

# Для очистки
make clean
```

## Установка зависимостей вручную

Если у вас нет менеджера пакетов, вы можете установить библиотеки вручную:

1. **Assimp**: Скачайте с https://www.assimp.org/ и установите
2. **GLM**: Скачайте с https://github.com/g-truc/glm и добавьте в include путь
3. **OpenGL**: Обычно уже установлен в системе

## Запуск

После успешной сборки вы можете запустить программу:

```bash
# Конвертация модели
./Model2SourceCpp convert --input model.fbx --output output_dir

# Компиляция модели
./Model2SourceCpp compile --qc model.qc --game garrysmod --output output_dir
```

## Устранение неполадок

Если у вас возникают проблемы с сборкой:

1. Убедитесь, что все зависимости установлены
2. Проверьте, что пути к библиотекам правильно указаны
3. Попробуйте очистить директорию сборки и начать заново

```bash
rm -rf build
mkdir build
cd build
cmake ..
cmake --build .
```

Если у вас есть дополнительные вопросы или проблемы, пожалуйста, обратитесь к документации или создайте issue в репозитории.