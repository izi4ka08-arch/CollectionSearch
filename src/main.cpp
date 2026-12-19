#include <iostream>
#include <vector>
#include <string>
#include <locale>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <memory>
#include <algorithm>
#include <cwctype>

#include "Document.hpp"
#include "Index.hpp"
#include "Tokenizer.hpp"
#include "SearchEngine.hpp"

void printSeparator(const std::wstring& title) {
    std::wcout << L"\n========== " << title << L" ==========\n";
}

void demoBasicSearch() {
    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    printSeparator(L"Базовый поиск (одиночное слово)");

    // Пример: поиск по нормативной документации
    Document fz152(1, L"ФЗ-152 О персональных данных", {
        L"Оператор персональных данных обязан обеспечить защиту персональных данных.",
        L"Согласие субъекта персональных данных должно быть осознанным и конкретным.",
        L"Передача персональных данных третьим лицам требует отдельного согласия субъекта."
    });

    Document fz63(2, L"ФЗ-63 Об электронной подписи", {
        L"Усиленная квалифицированная электронная подпись приравнивается к собственноручной подписи.",
        L"Сертификат ключа проверки электронной подписи выдается удостоверяющим центром.",
        L"Защита персональных данных владельца электронной подписи является обязательной."
    });

    Document gost27001(3, L"ГОСТ Р ИСО/МЭК 27001", {
        L"Система управления информационной безопасностью требует оценки рисков безопасности.",
        L"Персональные данные являются активом информационной безопасности организации.",
        L"Контроль доступа к персональным данным должен соответствовать политике безопасности."
    });

    Index index;
    index.registerDocument(fz152.id(), fz152.name(), fz152.lines());
    index.registerDocument(fz63.id(), fz63.name(), fz63.lines());
    index.registerDocument(gost27001.id(), gost27001.name(), gost27001.lines());

    Tokenizer::tokenize(fz152, index);
    Tokenizer::tokenize(fz63, index);
    Tokenizer::tokenize(gost27001, index);

    std::wcout << L"Поиск: \"персональные данные\"\n";
    auto results = engine.search(L"персональные данные", index);
    for (const auto& result : results) {
        const int id = result.doc_id;
        std::wcout << L"  Документ " << id << L": " << index.getDocName(id) << std::endl;
    }
}

void demoBooleanSearch() {
    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    printSeparator(L"Булевый поиск (AND / OR)");

    // Пример: техническая документация / API reference
    Document api1(1, L"API Аутентификация", {
        L"Метод POST /auth/login принимает email и password в теле запроса.",
        L"Возвращает JWT access token и refresh token в формате JSON.",
        L"Access token действителен 15 минут, refresh token — 30 дней."
    });

    Document api2(2, L"API Пользователи", {
        L"Метод GET /users/{id} возвращает профиль пользователя по идентификатору.",
        L"Требует заголовок Authorization: Bearer <access_token>.",
        L"Возвращает 401 если токен недействителен или истёк."
    });

    Document api3(3, L"API Роли и права", {
        L"Метод POST /roles назначает роль пользователю.",
        L"Доступно только для пользователей с ролью admin.",
        L"Проверка прав осуществляется через middleware авторизации."
    });

    Document api4(4, L"API Ошибки", {
        L"Стандартные коды ошибок: 400, 401, 403, 404, 500.",
        L"Тело ошибки содержит code, message и details для отладки.",
        L"Rate limiting возвращает 429 с заголовком Retry-After."
    });

    Index index;
    index.registerDocument(api1.id(), api1.name(), api1.lines());
    index.registerDocument(api2.id(), api2.name(), api2.lines());
    index.registerDocument(api3.id(), api3.name(), api3.lines());
    index.registerDocument(api4.id(), api4.name(), api4.lines());

    Tokenizer::tokenize(api1, index);
    Tokenizer::tokenize(api2, index);
    Tokenizer::tokenize(api3, index);
    Tokenizer::tokenize(api4, index);

    std::wcout << L"Поиск: \"access token AND refresh token\" (оба термина)\n";
    auto results_and = engine.search(L"access token AND refresh token", index);
    for (const auto& result : results_and) {
        const int id = result.doc_id;
        std::wcout << L"  Документ " << id << L": " << index.getDocName(id) << std::endl;
    }

    std::wcout << L"\nПоиск: \"JWT OR Bearer\" (хотя бы один термин)\n";
    auto results_or = engine.search(L"JWT OR Bearer", index);
    for (const auto& result : results_or) {
        const int id = result.doc_id;
        std::wcout << L"  Документ " << id << L": " << index.getDocName(id) << std::endl;
    }

    std::wcout << L"\nПоиск: \"авторизация ИЛИ аутентификация\" (русские операторы)\n";
    auto results_or_ru = engine.search(L"авторизация или аутентификация", index);
    for (const auto& result : results_or_ru) {
        const int id = result.doc_id;
        std::wcout << L"  Документ " << id << L": " << index.getDocName(id) << std::endl;
    }

    std::wcout << L"\nПоиск: \"роль admin AND middleware\" (комбинированный)\n";
    auto results_combo = engine.search(L"роль admin AND middleware", index);
    for (const auto& result : results_combo) {
        const int id = result.doc_id;
        std::wcout << L"  Документ " << id << L": " << index.getDocName(id) << std::endl;
    }
}

void demoRankedSearch() {
    SearchEngine engine(std::make_unique<RankedSearchStrategy>());
    printSeparator(L"Ранжированный поиск (TF-IDF)");

    // Пример: база знаний / статьи / документация
    Document art1(1, L"Руководство по безопасности PostgreSQL", {
        L"Настройка pg_hba.conf определяет правила аутентификации клиентов.",
        L"Используйте scram-sha-256 вместо md5 для паролей.",
        L"Ограничьте подключения по IP через listen_addresses и firewall.",
        L"Включите SSL/TLS для шифрования трафика между клиентом и сервером.",
        L"Регулярно обновляйте PostgreSQL для устранения уязвимостей."
    });

    Document art2(2, L"Оптимизация запросов в PostgreSQL", {
        L"EXPLAIN ANALYZE показывает план выполнения и фактическое время.",
        L"Индексы B-tree ускоряют поиск по равенству и диапазонам.",
        L"Частичные индексы экономят место для редко используемых значений.",
        L"Кластеризация таблицы (CLUSTER) улучшает последовательное чтение.",
        L"Настройка work_mem влияет на сортировку и хеш-соединения."
    });

    Document art3(3, L"Репликация и высокодоступность PostgreSQL", {
        L"Стриминговая репликация передаёт WAL записи на реплики в реальном времени.",
        L"Синхронная репликация гарантирует нулевую потерю данных (RPO=0).",
        L"Patroni или repmgr автоматизируют failover и управление кластером.",
        L"Слоты репликации (replication slots) предотвращают удаление нужных WAL.",
        L"Мониторинг lag реплик критичен для обнаружения задержек."
    });

    Document art4(4, L"Резервное копирование PostgreSQL", {
        L"pg_basebackup создаёт физическую копию кластера для Point-in-Time Recovery.",
        L"pg_dump выгружает логическую копию схемы и данных в SQL.",
        L"WAL-G или pgBackRest автоматизируют инкрементальные бэкапы в S3.",
        L"Тестирование восстановления (restore test) обязательно в CI/CD.",
        L"Храните бэкапы в другом регионе/зоне доступности для ДРП."
    });

    Document art5(5, L"Мониторинг PostgreSQL: ключевые метрики", {
        L"Метрики: connections, tps, cache_hit_ratio, deadlocks, replication_lag.",
        L"pg_stat_statements выявляет самые медленные и частые запросы.",
        L"Настройте алерты на превышение connections > 80% max_connections.",
        L"Отслеживайте возраст транзакций (xmin horizon) для предотвращения wraparound.",
        L"Grafana + Prometheus + postgres_exporter — стандартный стек мониторинга."
    });

    Index index;
    index.registerDocument(art1.id(), art1.name(), art1.lines());
    index.registerDocument(art2.id(), art2.name(), art2.lines());
    index.registerDocument(art3.id(), art3.name(), art3.lines());
    index.registerDocument(art4.id(), art4.name(), art4.lines());
    index.registerDocument(art5.id(), art5.name(), art5.lines());

    Tokenizer::tokenize(art1, index);
    Tokenizer::tokenize(art2, index);
    Tokenizer::tokenize(art3, index);
    Tokenizer::tokenize(art4, index);
    Tokenizer::tokenize(art5, index);

    std::wcout << L"Поиск: \"репликация синхронная WAL\"\n";
    auto results = engine.search(L"репликация синхронная WAL", index, 5);
    for (const auto& res : results) {
        std::wcout << L"  Документ " << res.doc_id << L" (" << index.getDocName(res.doc_id) << L") — score: " << res.score << std::endl;
        for (const auto& [line_num, snippet] : res.snippets) {
            std::wcout << L"    стр." << line_num << L": " << snippet << std::endl;
        }
    }

    std::wcout << L"\nПоиск: \"бэкап восстановление point-in-time\"\n";
    auto results2 = engine.search(L"бэкап восстановление point-in-time", index, 5);
    for (const auto& res : results2) {
        std::wcout << L"  Документ " << res.doc_id << L" (" << index.getDocName(res.doc_id) << L") — score: " << res.score << std::endl;
        for (const auto& [line_num, snippet] : res.snippets) {
            std::wcout << L"    стр." << line_num << L": " << snippet << std::endl;
        }
    }

    std::wcout << L"\nПоиск: \"индекс B-tree частичный кластеризация\"\n";
    auto results3 = engine.search(L"индекс B-tree частичный кластеризация", index, 5);
    for (const auto& res : results3) {
        std::wcout << L"  Документ " << res.doc_id << L" (" << index.getDocName(res.doc_id) << L") — score: " << res.score << std::endl;
        for (const auto& [line_num, snippet] : res.snippets) {
            std::wcout << L"    стр." << line_num << L": " << snippet << std::endl;
        }
    }
}

void demoFileLoading() {
    SearchEngine engine(std::make_unique<RankedSearchStrategy>());
    printSeparator(L"Загрузка документов из файлов");

    // Keep demo files in an isolated temporary directory.
    const auto demo_dir = std::filesystem::temp_directory_path() /
        ("collectionsearch_demo_" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(demo_dir);

    std::ofstream f1(demo_dir / "auth_api.md");
    f1 << "# API Аутентификация\n\n";
    f1 << "## POST /auth/login\n";
    f1 << "Принимает email и password. Возвращает JWT access_token и refresh_token.\n";
    f1 << "Access token TTL: 15 минут. Refresh token TTL: 30 дней.\n";
    f1.close();

    std::ofstream f2(demo_dir / "users_api.md");
    f2 << "# API Пользователи\n\n";
    f2 << "## GET /users/{id}\n";
    f2 << "Требует Authorization: Bearer <token>. Возвращает 401 при невалидном токене.\n";
    f2 << "## POST /users\n";
    f2 << "Создание пользователя. Проверяет уникальность email.\n";
    f2.close();

    std::ofstream f3(demo_dir / "database.md");
    f3 << "# PostgreSQL Настройка\n\n";
    f3 << "## pg_hba.conf\n";
    f3 << "Настройка правил аутентификации: scram-sha-256, SSL, IP ограничения.\n";
    f3 << "## Резервное копирование\n";
    f3 << "pg_basebackup для физических бэкапов. pg_dump для логических.\n";
    f3 << "WAL-G для инкрементальных бэкапов в S3.\n";
    f3.close();

    std::ofstream f4(demo_dir / "monitoring.md");
    f4 << "# Мониторинг PostgreSQL\n\n";
    f4 << "## Ключевые метрики\n";
    f4 << "connections, tps, cache_hit_ratio, deadlocks, replication_lag.\n";
    f4 << "pg_stat_statements для анализа медленных запросов.\n";
    f4 << "Grafana + Prometheus + postgres_exporter.\n";
    f4.close();

    std::vector<Document> docs;
    Index index;

    const auto demo_dir_u8 = demo_dir.u8string();
    const std::string demo_dir_utf8(demo_dir_u8.begin(), demo_dir_u8.end());
    bool ok = Tokenizer::loadDocumentsFromDirectory(demo_dir_utf8, docs, index);
    if (ok) {
        std::wcout << L"Загружено документов: " << docs.size() << std::endl;
        for (const auto& doc : docs) {
            std::wcout << L"  ID=" << doc.id() << L" Имя=" << doc.name() << L" Строк=" << doc.lines().size() << std::endl;
        }

        std::wcout << L"\nПоиск: \"access_token refresh_token JWT\"\n";
        auto results = engine.search(L"access_token refresh_token JWT", index, 10);
        for (const auto& res : results) {
            std::wcout << L"  Документ " << res.doc_id << L" (" << index.getDocName(res.doc_id) << L") — score: " << res.score << std::endl;
            for (const auto& [line_num, snippet] : res.snippets) {
                std::wcout << L"    стр." << line_num << L": " << snippet << std::endl;
            }
        }

        std::wcout << L"\nПоиск: \"pg_basebackup WAL-G S3\"\n";
        auto results2 = engine.search(L"pg_basebackup WAL-G S3", index, 10);
        for (const auto& res : results2) {
            std::wcout << L"  Документ " << res.doc_id << L" (" << index.getDocName(res.doc_id) << L") — score: " << res.score << std::endl;
            for (const auto& [line_num, snippet] : res.snippets) {
                std::wcout << L"    стр." << line_num << L": " << snippet << std::endl;
            }
        }
    } else {
        std::wcout << L"Не удалось загрузить документы.\n";
    }

    // Cleanup
    std::error_code cleanup_error;
    std::filesystem::remove_all(demo_dir, cleanup_error);
}

void demoPdfAndDocxSearch() {
    printSeparator(L"Поиск в PDF и DOCX");
#ifdef COLLECTIONSEARCH_DATA_DIR
    const std::string data_path = COLLECTIONSEARCH_DATA_DIR;
#else
    const std::string data_path = "data";
#endif
    const std::filesystem::path directory(std::u8string(data_path.begin(), data_path.end()));
    std::wcout << L"Каталог документов: " << directory.wstring() << L'\n';
    std::vector<Document> docs;
    Index index;
    if (!Tokenizer::loadDocumentsFromDirectory(data_path, docs, index)) {
        std::wcout << L"Не удалось загрузить документы. Проверьте каталог и наличие pdftotext для PDF.\n";
        return;
    }

    const auto extensionOf = [](std::wstring name) {
        std::transform(name.begin(), name.end(), name.begin(),
            [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
        if (name.ends_with(L".pdf")) return std::wstring(L"PDF");
        if (name.ends_with(L".docx")) return std::wstring(L"DOCX");
        return std::wstring{};
    };

    const Document* pdf = nullptr;
    const Document* docx = nullptr;
    for (const auto& doc : docs) {
        const auto format = extensionOf(doc.name());
        if (format.empty()) continue;
        std::wcout << L"  " << doc.name() << L" — строк текста: " << doc.lines().size() << L'\n';
        if (format == L"PDF" && !pdf) pdf = &doc;
        if (format == L"DOCX" && !docx) docx = &doc;
    }

    SearchEngine engine(std::make_unique<RankedSearchStrategy>());
    for (const Document* doc : {pdf, docx}) {
        if (!doc) continue;
        for (const auto& line : doc->lines()) {
            const auto tokens = Tokenizer::tokenizeText(line);
            if (tokens.empty()) continue;
            const auto& query = tokens.front();
            std::wcout << L"Пример поиска в " << extensionOf(doc->name()) << L": " << query << L'\n';
            for (const auto& result : engine.search(query, index, static_cast<int>(docs.size()))) {
                if (result.doc_id != doc->id()) continue;
                std::wcout << L"  " << doc->name() << L" score=" << result.score << L'\n';
                for (const auto& [line_number, text] : result.snippets) {
                    std::wcout << L"    " << line_number << L": " << text << L'\n';
                }
            }
            break;
        }
    }
    if (!pdf && !docx) {
        std::wcout << L"В data нет доступных PDF или DOCX. Для PDF нужен pdftotext из Poppler.\n";
    }
}

void demoPolymorphicSearch() {
    printSeparator(L"Полиморфный поиск");
    const Document first(0, L"Первый", {L"search engine search"});
    const Document second(1, L"Второй", {L"search index"});
    Index index;
    for (const Document* doc : {&first, &second}) {
        index.registerDocument(doc->id(), doc->name(), doc->lines());
        Tokenizer::tokenize(*doc, index);
    }

    SearchEngine engine(std::make_unique<BooleanSearchStrategy>());
    for (const auto& result : engine.search(L"search", index)) {
        std::wcout << L"Булевый поиск: " << index.getDocName(result.doc_id) << L'\n';
    }
    engine.setStrategy(std::make_unique<RankedSearchStrategy>());
    for (const auto& result : engine.search(L"search", index)) {
        std::wcout << L"Ранжированный поиск: " << index.getDocName(result.doc_id)
                   << L" score=" << result.score << L'\n';
    }
}

int main() {
    std::setlocale(LC_ALL, "");

    std::wcout << L"╔══════════════════════════════════════════════════════════════╗\n";
    std::wcout << L"║           CollectionSearch — Демонстрация возможностей       ║\n";
    std::wcout << L"║              Система полнотекстового поиска на C++20         ║\n";
    std::wcout << L"╚══════════════════════════════════════════════════════════════╝\n";

    demoBasicSearch();
    demoBooleanSearch();
    demoRankedSearch();
    demoFileLoading();
    demoPdfAndDocxSearch();
    demoPolymorphicSearch();

    printSeparator(L"Завершено");
    return 0;
}
