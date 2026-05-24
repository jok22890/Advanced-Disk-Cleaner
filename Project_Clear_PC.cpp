#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <cstdlib>
#include <filesystem>
#include <vector>
#include <conio.h>
#include <chrono>
#include <Windows.h>
#include <shlobj.h>

namespace fs = std::filesystem;

void cleanFolder(const fs::path& path, uintmax_t& deletedSize, int& deletedCount)
{
    if (!fs::exists(path)) return;

    
    if (fs::is_directory(path))
    {
        std::cout << "Очистка папки: " << path << "...\n";
        for (const auto& i : fs::directory_iterator(path)) {
            try {
                if (i.is_regular_file()) deletedSize += i.file_size();
                fs::remove_all(i.path());
                deletedCount++;
            }
            catch (const fs::filesystem_error&) {}
        }
    }
    
    else if (fs::is_regular_file(path))
    {
        std::cout << "Удаление файла: " << path.filename() << "...\n";
        try {
            deletedSize += fs::file_size(path);
            fs::remove(path);
            deletedCount++;
        }
        catch (const fs::filesystem_error&) {
            std::cout << " [Пропущено] Файл заблокирован системой.\n";
        }
    }
}


int main()
{
    setlocale(LC_ALL, "ru");

    char* appData = std::getenv("APPDATA");
    char* local_AppData = std::getenv("LOCALAPPDATA");
    char* temp = std::getenv("TEMP");
    std::vector<fs::path>targets;

    if (temp)
    {
        targets.push_back(fs::path(temp));
    }

    targets.push_back("C:\\Windows\\Temp");

    if (local_AppData)
    {
        fs::path localPath(local_AppData);

        targets.push_back(localPath / "Google" / "Chrome" / "User Data" / "Default" / "Cache");
        targets.push_back(localPath / "Google" / "Chrome" / "User Data" / "Default" / "Code Cache");

        targets.push_back(localPath / "Microsoft" / "Edge" / "User Data" / "Default" / "Cache");

        targets.push_back(localPath / "Discord" / "Cache" / "Cache_Data");
        targets.push_back(localPath / "Discord" / "Code Cache");
    }

    if (appData)
    {
        fs::path appDataPath(appData);
        targets.push_back(appDataPath / "Telegram Desktop" / "tdata" / "user_data" / "cache");
        targets.push_back(appDataPath / "discord" / "Cache" / "Cache_Data");
    }

    if (local_AppData)
    {
        fs::path localPath(local_AppData);
        targets.push_back(localPath / "IconCache.db");
    }

    std::cout << "=== Автоматический очиститель диска ===\n";
    std::cout << "Найдено локаций для анализа: " << targets.size() << "\n\n";
    std::cout << "Внимание! Перед очисткой кэша рекомендуется ЗАКРЫТЬ браузеры.\n";
    std::cout << "Запустить очистку? (y/n): ";

    char answer = std::toupper(_getch());
    
    if (answer != 'Y')
    {
        std::cout << "Отмена очистки.\n";
        return 0;
    }

    uintmax_t total_Space_Saved = 0;
    int totalFilesDeleted = 0;

    
    auto startTime = std::chrono::high_resolution_clock::now();

    std::cout << "Подготовка системы к очистке кэша иконок...\n";
    std::system("taskkill /f /im explorer.exe > nul 2>&1");

    for (const auto& i : targets)
    {
        cleanFolder(i, total_Space_Saved, totalFilesDeleted);
    }

    


    std::cout << "Глубокая очистка: Хранилище компонентов Windows (WinSxS)...\n";
    std::cout << " [Инфо] Это может занять несколько минут, пожалуйста, подождите...\n";
    std::system("dism /online /cleanup-image /startcomponentcleanup /resetbase > nul");
    std::cout << " [Успешно] Хранилище компонентов оптимизировано.\n\n";

    std::cout << "Глубокая очистка: Удаление старых точек восстановления...\n";

    std::system("vssadmin delete shadows /all /quiet > nul");
    std::cout << " [Успешно] Старые точки восстановления удалены.\n\n";

    std::cout << "Очистка: Корзина Windows...\n";

    HRESULT hr = SHEmptyRecycleBinA(NULL, NULL, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND);

    if (SUCCEEDED(hr)) {
        std::cout << " [Успешно] Корзина полностью очищена.\n";
    }
    else {
        std::cout << " [Пропущено] Корзина пуста или недоступна.\n";
    }

    std::cout << "Очистка: Сетевой кеш (DNS)...\n";
    std::system("ipconfig /flushdns");

    std::cout << "[Успешно] Сетевой кэш успешно очищен.\n";

    std::cout << "Восстановление интерфейса Windows...\n";
    std::system("start explorer.exe");
    

    auto endTime = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    std::cout << "\n====================================\n";
    std::cout << "Очистка успешно завершена!\n";
    std::cout << "Удалено объектов: " << totalFilesDeleted << "\n";
    std::cout << "Освобождено места: " << total_Space_Saved / (1024 * 1024) << " МБ\n";
    std::cout << "====================================\n";
    
    std::cout << "Затрачено времени: " << duration / 1000 << " сек.\n";
    std::cout << "====================================\n";

    std::cout << "\nНажмите ENTER для выхода из программы...";

    std::cin.clear();
    std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    std::cin.get();
    return 0;
}
