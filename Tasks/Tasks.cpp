#include "Tasks.hpp"
#include <fstream>
#include <sstream>

using namespace std;
// 1. FUNGSI CRUD
void addTask(Tasks* &firstTask, string title, string category) {
    // system("clear"); // Bersihkan layar (gunakan "clear" untuk Linux/Mac, gunakan "cls" untuk Windows)
    Tasks* newTask = new Tasks();

    // Menentukan ID secara otomatis berdasarkan tugas terakhir
    if (firstTask == nullptr) {
        newTask->id = 1; // ID pertama
    } else {
        Tasks* current = firstTask;
        while (current->nextTask != nullptr) {
            current = current->nextTask;
        }
        newTask->id = current->id + 1; // ID berikutnya
    }

    newTask->title = title;
    newTask->category = category;
    newTask->isCompleted = false;
    newTask->nextTask = nullptr;

    // Memasukkan tugas baru ke urutan paling akhir (Append)
    if (firstTask == nullptr) {
        firstTask = newTask; // Tugas pertama
    } else {
        Tasks* current = firstTask;
        while (current->nextTask != nullptr) {
            current = current->nextTask;
        }
        current->nextTask = newTask; // Tambahkan tugas baru di akhir
    }
}

bool markTaskCompleted(Tasks* firstTask, int searchId) {
    Tasks* current = firstTask;
    while (current != nullptr) {
        if (current->id == searchId) {
            current->isCompleted = true;
            return true;
        }
        current = current->nextTask;
    }
    return false;
}

bool deleteTask(Tasks* &firstTask, StackTask* &undoHistory, int deleteId) {
    Tasks* current = firstTask;
    Tasks* previousTask = nullptr;

    while (current != nullptr) {
        if (current->id == deleteId) {
            saveToUndoHistory(undoHistory, current->id, current->title);

            if (previousTask == nullptr) {
                firstTask = current->nextTask;
            } else {
                previousTask->nextTask = current->nextTask;
            }
            delete current;
            return true; // berhasil dihapus
        }
        previousTask = current;
        current = current->nextTask;
    }
    return false; // Id tidak ditemukan
}

// 2. FUNGSI ARRAY STATIS
void addFavoriteCategory(FavoriteTask categories[], int &currentSize, int maxSize, string newCategory){
    if (currentSize >= maxSize) return;
    categories[currentSize].refId = currentSize + 1;
    categories[currentSize].taskCategory = newCategory;
    currentSize++;
}

// 3. FUNGSI SEARCHING BY NAME (LINEAR SEARCH)
Tasks* searchTask(Tasks* firstTask, const string &keyword) {
    // system("clear"); // Bersihkan layar (gunakan "clear" untuk Linux/Mac, gunakan "cls" untuk Windows)
    // Todo: Implementasi fungsi pencarian tugas berdasarkan nama (linear search)
    Tasks* current = firstTask;
    while (current != nullptr) {
        // jika nama tugas mengandung kata kunci
        if (current->title.find(keyword) != string::npos){
            // Kembalikan node yang ditemukan agar bisa ditampilkan di UI Qt
            return current;
        }
        current = current->nextTask;
    }
    return nullptr;
}

// 4. FUNGSI SORTING (BUBBLE SORT)
void sortTasks(Tasks* &firstTask) {
    // system("clear"); // Bersihkan layar (gunakan "clear" untuk Linux/Mac, gunakan "cls" untuk Windows)
    // Todo: Implementasi fungsi pengurutan tugas
    if (firstTask == nullptr || firstTask->nextTask == nullptr) return;

    bool swapped;
    Tasks* ptr1;
    Tasks* lptr = nullptr;

    do {
        swapped = false;
        ptr1 = firstTask;

        while (ptr1->nextTask != lptr) {
            // Mengurutkan: Belum Selesai (0) diletakkan di atas yang Selesai (1)
            if (ptr1->isCompleted > ptr1->nextTask->isCompleted) {
                swap(ptr1->id, ptr1->nextTask->id);
                swap(ptr1->title, ptr1->nextTask->title);
                swap(ptr1->isCompleted, ptr1->nextTask->isCompleted);
                swapped = true;
            }
            ptr1 = ptr1->nextTask;
        }
        lptr = ptr1;
    } while (swapped);   
}

// 5. FUNGSI STACK (UNDO)
void saveToUndoHistory(StackTask* &undoHistory, int id, string title) {
    StackTask* newHistory = new StackTask();
    newHistory->deleteId = id;
    newHistory->deleteTitle = title;
    newHistory->lowerHistory = undoHistory;
    undoHistory = newHistory;
}

void restoreDeletedTask(StackTask* &undoHistory, Tasks* &firstTask) {
    // system("clear"); // Bersihkan layar (gunakan "clear" untuk Linux/Mac, gunakan "cls" untuk Windows)
    // Todo: Implementasi fungsi Stack undo
    if (undoHistory == nullptr) return;

    // Ambil data teratas stack, kembalikan sebagai node pertama di Linked List (Insert First)
    Tasks* restored = new Tasks();
    restored->id = undoHistory->deleteId;
    restored->title = undoHistory->deleteTitle;
    restored->isCompleted = false;
    restored->nextTask = firstTask;
    firstTask = restored;

    // Pop elemen teratas stack
    StackTask* temp = undoHistory;
    undoHistory = undoHistory->lowerHistory;
    delete temp;
}

// 6. FUNGSI QUEUE (RECOMMENDATION)
void joinQueue(QueueTask* &frontTask, QueueTask* &rearTask, int id, string title) {
    // Todo: Implementasi fungsi untuk menambahkan tugas ke dalam queue rekomendasi
    QueueTask* newTask = new QueueTask();
    newTask->id = id;
    newTask->title = title;
    newTask->behindTask = nullptr;

    if (rearTask == nullptr) {
        frontTask = rearTask = newTask;
    } else {
        rearTask->behindTask = newTask;
        rearTask = newTask;
    }
}

void leaveQueue(QueueTask* &frontTask, QueueTask* &rearTask) {
    // Todo: Implementasi fungsi untuk mengeluarkan tugas dari queue rekomendasi
    if (frontTask == nullptr) return;
    
    QueueTask* temp = frontTask;
    frontTask = frontTask->behindTask;
    if (frontTask == nullptr) {
        rearTask = nullptr;
    }
    delete temp;
}

QueueTask* showWorkRecomendation(Tasks* firstTask) {
    // system("clear"); // Bersihkan layar (gunakan "clear" untuk Linux/Mac, gunakan "cls" untuk Windows)
    QueueTask* frontTask = nullptr;
    QueueTask* rearTask = nullptr;

    // Ambil semua tugas yang belum selesai dan masukkan ke dalam queue rekomendasi
    Tasks* current = firstTask;
    while (current != nullptr) {
        if (!current->isCompleted) {
            joinQueue(
                frontTask, 
                rearTask, 
                current->id, 
                current->title
            );
        }
        current = current->nextTask;
    }

    return frontTask;
}

// 7. FUNGSI UNTUK MENYIMPAN DAN MEMUAT DATA TUGAS KE/DARI FILE
void saveTasksToFile(Tasks* firstTask, const string &filename) {
    ofstream file(filename);
    if (!file) return;

    Tasks* current = firstTask;
    while (current != nullptr) {
        // Format: ID|Title|Category|Status
        file << current->id << "|" << current->title << "|" << current->category << "|" << current->isCompleted << endl;
        current = current->nextTask;
    }
    file.close();
}

void loadTasksFromFile(Tasks* &firstTask, const string &filename) {
    ifstream file(filename);
    if (!file) return;

    string fileLine;
    Tasks* lastTask = nullptr;

    while (getline(file, fileLine)) {
        stringstream ss(fileLine);
        string idStr, title, category, statusStr;

        getline(ss, idStr, '|');
        getline(ss, title, '|');
        getline(ss, category, '|');
        getline(ss, statusStr);

        if (!idStr.empty() && !title.empty() && !statusStr.empty()) {
            Tasks* newTask = new Tasks();
            newTask->id = stoi(idStr);
            newTask->title = title;
            newTask->category = category;
            newTask->isCompleted = (statusStr == "1");
            newTask->nextTask = nullptr;

            if (firstTask == nullptr) {
                firstTask = newTask; // Tugas pertama
                lastTask = newTask;
            } else {
                lastTask->nextTask = newTask; // Tambahkan tugas baru di akhir
                lastTask = newTask; // Update lastTask ke tugas yang baru ditambahkan
            }
        }
    }
    file.close();
}

