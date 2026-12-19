# CollectionSearch — Система полнотекстового поиска


Реализует полнотекстовый поиск по коллекции документов с использованием **инвертированного индекса** и двух стратегий поиска: булевой (AND/OR) и ранжированной (TF-IDF).

---

## 🎯 Возможности

| Режим | Описание |
|-------|----------|
| **Поиск по слову** | Булева стратегия обрабатывает запрос из одного терма |
| **Булевый поиск** | Поддержка операторов `AND` / `OR` (и `И` / `ИЛИ` на русском) |
| **Ранжированный поиск (TF-IDF)** | Скоринг документов по релевантности, вывод сниппетов (фрагментов строк с совпадениями) |
| **Загрузка из файлов** | Рекурсивное чтение текстовых файлов, PDF и DOCX |
| **Unicode** | Чтение UTF-8; распознавание букв зависит от системной локали |

---

## 🏗 Архитектура

```
CollectionSearch/
├── include/
│   ├── Document.hpp      // Класс документа (id, имя, строки)
│   ├── DocumentExtractor.hpp
│   ├── Index.hpp         // Инвертированный индекс + метаданные
│   ├── Tokenizer.hpp     // Токенизация + загрузка файлов
│   └── SearchEngine.hpp  // Поисковый движок и стратегии
├── src/
│   ├── Document.cpp
│   ├── DocumentExtractor.cpp
│   ├── Index.cpp
│   ├── Tokenizer.cpp
│   ├── SearchEngine.cpp
│   └── main.cpp          // Демонстрация всех режимов
├── tests/                // Тесты и примеры PDF/DOCX
├── third_party/          // Исходники miniz и tinyxml2 с лицензиями
├── data/                 // Документы для индексации
├── docs/                 // Материалы проекта
├── codex-workspace/      // Временные файлы, исключённые из Git
├── CMakeLists.txt
└── README.md
```

### Основные классы

| Класс | Ответственность |
|-------|-----------------|
| `Document` | Хранит `id`, `name`, `vector<wstring> lines` |
| `Tokenizer` | Разбивает текст на токены (буквы → нижний регистр, разделители отбрасываются), загружает файлы с диска |
| `Index` | `unordered_map<wstring, vector<WordInfo>>` — слово → список `{doc_id, line_num, count}`. Также хранит имена документов и их строки для генерации сниппетов |
| `SearchEngine` | Выполняет запрос через выбранную стратегию, поддерживает её смену через `setStrategy()` |
| `SearchStrategy` | Абстрактный интерфейс поиска с виртуальным методом `search()` |
| `BooleanSearchStrategy` | Булев поиск по AND/OR |
| `RankedSearchStrategy` | Ранжирование TF-IDF, оценка и сниппеты |

Метод `SearchEngine::search()` вызывает выбранную реализацию через виртуальный метод. Результат запроса имеет тип `vector<SearchResult>`. Для булевого поиска `score` равен нулю, а `snippets` пуст.

### Алгоритм токенизации
1. Проход по символам строки
2. Если `iswalnum(c)` или символ равен `_`, добавляем его в буфер в нижнем регистре через `towlower`
3. Разделитель → если буфер не пуст, отправляем слово в индекс, очищаем буфер
4. В конце строки — сбрасываем остаток буфера

### Обновление индекса
При добавлении слова проверяется, есть ли уже запись для пары `(doc_id, line_num)`:
- **Есть** → инкремент `count`
- **Нет** → новая запись `{doc_id, line_num, count=1}`

### TF-IDF скоринг
```
TF = 1 + log(число вхождений термина в документе)
IDF = log(1 + (N - df + 0.5) / (df + 0.5))
Score = Σ(TF × IDF) по уникальным терминам запроса
```

`N` — число документов, `df` — число документов с данным термом. `score` в результатах содержит сумму весов. Чем она выше, тем выше документ в выдаче. Это относительная оценка для одного запроса и коллекции.

Например, в демонстрации запрос `search` встречается в обоих документах. В тексте `search engine search` вес терма даёт `score ≈ 0.3087`, а в `search index` — `score ≈ 0.1823`.

### Полиморфный поиск

`SearchEngine` вызывает метод выбранной реализации `SearchStrategy`. Булева стратегия возвращает документы по условиям AND/OR. Ранжированная стратегия вычисляет `score`, сортирует выдачу и добавляет сниппеты. Стратегию можно сменить во время работы программы.

```cpp
SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
auto matches = engine.search(L"search", index);
engine.setStrategy(std::make_unique<RankedSearchStrategy>());
auto ranked = engine.search(L"search", index);
```

---

## 🚀 Сборка и запуск

### Требования
- **C++20** компилятор (MSVC 19.40+, GCC 11+, Clang 13+)
- **CMake 3.20+**

### Windows (Visual Studio / MSVC)
```cmd
cd cmake-build-debug
cmake .. -G "Visual Studio 17 2022" -A x64
cmake --build . --config Debug
.\Debug\csearch.exe
```

### Linux / macOS (GCC / Clang + Ninja)
```bash
mkdir build && cd build
cmake .. -G Ninja -DCMAKE_BUILD_TYPE=Debug
ninja
./csearch
```

### CLion
Открыть папку проекта → CMake автоматически настроится → Run ▶ `csearch`

---

## 📂 Папка `data/` — ваши документы

В корне проекта есть папка **`data/`** — это **рабочая директория для ваших документов**.

### Как использовать:
```cpp
std::vector<Document> docs;
Index index;

// Рекурсивно загружает ВСЕ поддерживаемые файлы из data/
Tokenizer::loadDocumentsFromDirectory("data", docs, index);

// Ищем
SearchEngine engine(std::make_unique<RankedSearchStrategy>());
auto results = engine.search(L"ваш запрос", index, 10);
```

### Поддерживаемые форматы (автоматически):
| Категория | Расширения |
|-----------|------------|
| Текст / Документация | `.txt`, `.md` |
| Документы | `.pdf`, `.docx` |
| C / C++ | `.cpp`, `.hpp`, `.h`, `.c`, `.cc`, `.cxx`, `.hh`, `.hxx` |
| Python / веб / данные | `.py`, `.json`, `.yaml`, `.yml`, `.html`, `.css`, `.js`, `.ts` |
| *Добавить свои* | В `Tokenizer.cpp` → `loadDocumentsFromDirectory` |

### Извлечение текста из PDF и DOCX

DOCX обрабатывается встроенными библиотеками miniz и tinyxml2. Извлекается основной текст документа, включая абзацы и таблицы. Колонтитулы, изображения и комментарии не индексируются.

Для PDF требуется утилита `pdftotext` из [Poppler](https://poppler.freedesktop.org/). В Windows можно использовать [сборку Poppler](https://github.com/oschwartz10612/poppler-windows/releases). Добавьте каталог с утилитой в `PATH` или укажите полный путь к ней через переменную окружения `COLLECTIONSEARCH_PDFTOTEXT`.

При настройке CMake приложение также запоминает найденный путь `PDFTOTEXT_EXECUTABLE`. Его можно указать через `-DPDFTOTEXT_EXECUTABLE=/path/to/pdftotext`. Переменная окружения имеет приоритет.

Демонстрация в `main.cpp` читает `data/` из корня исходного проекта, заданного при сборке CMake. Поэтому запуск из CLion или каталога сборки использует одну папку документов.

```powershell
$env:COLLECTIONSEARCH_PDFTOTEXT = 'C:\poppler\Library\bin\pdftotext.exe'
```

Для Linux и macOS переменная задаётся аналогично через `export`. PDF со сканами без текстового слоя требуют предварительного OCR. Зашифрованные или повреждённые файлы могут не загрузиться. При загрузке каталога файлы, из которых не удалось извлечь текст, пропускаются.

CTest запускает проверку PDF, если `pdftotext` найден при конфигурации CMake. Путь можно передать явно через `-DPDFTOTEXT_EXECUTABLE=/path/to/pdftotext`. Проверка DOCX доступна без Poppler.

### Пример структуры:
```
data/
├── laws/
│   ├── fz152.txt
│   └── fz63.txt
├── docs/
│   ├── api.md
│   └── postgres.md
└── code/
    ├── main.cpp
    └── utils.hpp
```
```cpp
// Загрузит всё выше рекурсивно одной командой
Tokenizer::loadDocumentsFromDirectory("data", docs, index);
```

> В `main.cpp` демо создаёт отдельную папку во временном каталоге системы и удаляет только её. `data/` остаётся постоянной папкой для ваших документов.

---

## 💡 Примеры использования

### В коде (C++) — поиск по нормативной документации
```cpp
#include "Document.hpp"
#include "Index.hpp"
#include "Tokenizer.hpp"
#include "SearchEngine.hpp"
#include <memory>

int main() {
    std::setlocale(LC_ALL, "");

    // Пример: поиск по текстам Федеральных законов / ГОСТов
    Document fz1(1, L"ФЗ-152 О персональных данных",
        {L"Оператор персональных данных обязан обеспечить защиту данных.",
         L"Согласие субъекта персональных данных должно быть осознанным.",
         L"Передача данных третьим лицам требует отдельного согласия."});

    Document fz2(2, L"ФЗ-63 Об электронной подписи",
        {L"Усиленная квалифицированная электронная подпись приравнивается к собственноручной.",
         L"Сертификат ключа проверки выдается удостоверяющим центром.",
         L"Защита персональных данных владельца подписи обязательна."});

    Document gost(3, L"ГОСТ Р ИСО/МЭК 27001",
        {L"Система управления информационной безопасностью требует оценки рисков.",
         L"Персональные данные являются активом информационной безопасности.",
         L"Контроль доступа к данным должен соответствовать политике безопасности."});

    Index index;
    index.registerDocument(fz1.id(), fz1.name(), fz1.lines());
    index.registerDocument(fz2.id(), fz2.name(), fz2.lines());
    index.registerDocument(gost.id(), gost.name(), gost.lines());

    Tokenizer::tokenize(fz1, index);
    Tokenizer::tokenize(fz2, index);
    Tokenizer::tokenize(gost, index);

    // 1. Базовый поиск — найти все документы, упоминающие "персональные данные"
    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    auto matches = engine.search(L"персональные данные", index);
    // Результат: ФЗ-152, ФЗ-63, ГОСТ 27001

    // 2. Булевый поиск — документы, где есть И "электронная подпись" И "персональные данные"
    auto matches_and = engine.search(L"электронная подпись AND персональные данные", index);
    // Результат: ФЗ-63 (обязательность защиты ПДн владельца подписи)

    // 3. Булевый поиск — документы про "защита" ИЛИ "безопасность"
    auto matches_or = engine.search(L"защита OR безопасность", index);
    // Результат: все три документа

    // 4. Ранжированный поиск — релевантность к запросу "согласие субъекта передача третьим лицам"
    engine.setStrategy(std::make_unique<RankedSearchStrategy>());
    auto results = engine.search(L"согласие субъекта передача третьим лицам", index, 5);
    for (const auto& r : results) {
        std::wcout << L"Doc " << r.doc_id << L" (" << index.getDocName(r.doc_id) << L") score=" << r.score << L"\n";
        for (auto [line, text] : r.snippets) {
            std::wcout << L"  [" << line << L"] " << text << L"\n";
        }
    }
    // Топ-1: ФЗ-152 (прямое попадание терминов "согласие", "субъект", "передача", "третьим лицам")
}
```

### Загрузка из директории — поиск по кодовой базе
```cpp
std::vector<Document> docs;
Index index;
Tokenizer::loadDocumentsFromDirectory("src", docs, index);
// Загружены все .cpp, .hpp, .h файлы проекта

// Поиск использований std::vector и push_back
SearchEngine engine(std::make_unique<RankedSearchStrategy>());
auto results = engine.search(L"vector push_back", index, 10);

// Поиск классов, наследующихся от std::exception
engine.setStrategy(std::make_unique<BooleanSearchStrategy>());
auto results2 = engine.search(L"exception AND public", index);
```

---

## Пример полиморфного поиска

Демонстрация использует документы «Первый» с текстом `search engine search` и «Второй» с текстом `search index`. Для запроса `search` вывод выглядит так.

```text
========== Полиморфный поиск ==========
Булевый поиск: Первый
Булевый поиск: Второй
Ранжированный поиск: Первый score=0.308697
Ранжированный поиск: Второй score=0.182322
```

В первом документе слово встречается дважды, во втором один раз. После смены стратегии движок сортирует документы по вычисленному баллу.

---

## 📁 Структура индекса (внутреннее представление)

```
Index::data_ : unordered_map<wstring, vector<WordInfo>>

"персональные" → [
  {doc_id: 1, line_num: 1, count: 1},   // ФЗ-152 стр.1: "Оператор персональных данных..."
  {doc_id: 1, line_num: 2, count: 2},   // ФЗ-152 стр.2: "Согласие субъекта персональных данных..."
  {doc_id: 2, line_num: 3, count: 1},   // ФЗ-63  стр.3: "Защита персональных данных..."
  {doc_id: 3, line_num: 2, count: 1}    // ГОСТ   стр.2: "Персональные данные являются..."
]

"данные" → [
  {doc_id: 1, line_num: 1, count: 1},
  {doc_id: 1, line_num: 2, count: 1},
  {doc_id: 1, line_num: 3, count: 1},
  {doc_id: 2, line_num: 3, count: 1},
  {doc_id: 3, line_num: 2, count: 1},
  {doc_id: 3, line_num: 3, count: 1}    // "доступа к данным"
]

Index::doc_names_   : {1 → "ФЗ-152 О персональных данных", 2 → "ФЗ-63 Об электронной подписи", 3 → "ГОСТ Р ИСО/МЭК 27001"}
Index::doc_lines_   : {1 → [L"Оператор персональных...", L"Согласие субъекта...", L"Передача данных..."], ...}
```

---
