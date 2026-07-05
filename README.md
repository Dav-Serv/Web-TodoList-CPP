# Guidebook Program Web Todo List

## 1. Gambaran Umum

Web Todo List adalah aplikasi manajemen tugas berbasis web yang menggunakan frontend HTML, CSS, dan JavaScript, serta backend C++.

Program ini dibuat untuk menerapkan beberapa konsep Struktur Data, yaitu:

- Linked List untuk menyimpan daftar tugas.
- Stack untuk fitur undo hapus tugas.
- Queue untuk rekomendasi urutan pengerjaan.
- Array statis untuk menyimpan kategori favorit.
- Searching untuk mencari tugas berdasarkan judul.
- Sorting untuk mengurutkan tugas berdasarkan status.
- File handling untuk menyimpan dan memuat data tugas.

Frontend berjalan di browser, sedangkan seluruh data diproses oleh server C++ melalui REST API.

## 2. Struktur Folder

```text
Web-TodoList-CPP/
├── Makefile
├── server.cpp
├── server.exe         ← hasil build (otomatis dibuat saat make)
├── httplib.h
├── data_todo.txt
├── Tasks/
│   ├── Tasks.hpp
│   └── Tasks.cpp
└── web/
    ├── index.html
    ├── app.js
    └── style.css
```

Keterangan:

- `server.cpp`: file utama backend C++ yang menjalankan HTTP server dan endpoint API.
- `Tasks/Tasks.hpp`: deklarasi struct dan fungsi manajemen tugas.
- `Tasks/Tasks.cpp`: implementasi struktur data dan operasi tugas.
- `httplib.h`: library header-only untuk membuat server HTTP di C++.
- `Makefile`: konfigurasi build program backend.
- `data_todo.txt`: file penyimpanan data tugas.
- `web/index.html`: struktur tampilan halaman web.
- `web/app.js`: logika frontend dan komunikasi ke API.
- `web/style.css`: desain tampilan aplikasi.

## 3. Kebutuhan Program

Pastikan perangkat sudah memiliki:

- Compiler C++ `g++` (MinGW-w64 direkomendasikan untuk Windows).
- `make` (tersedia via MinGW atau `mingw32-make`).
- Browser modern, misalnya Chrome, Firefox, atau Edge.
- Sistem operasi Windows.

Program menggunakan standar C++17.

> **Cara install MinGW-w64 di Windows:**
> Download dan install dari [winlibs.com](https://winlibs.com/) atau via [MSYS2](https://www.msys2.org/).
> Pastikan folder `bin` MinGW sudah ditambahkan ke `PATH`.

## 4. Cara Menjalankan Program

Buka Command Prompt atau PowerShell, lalu masuk ke folder proyek:

```cmd
cd C:\path\ke\Web-TodoList-CPP
```

Build server:

```cmd
make
```

> Jika menggunakan MinGW, gunakan `mingw32-make` jika perintah `make` tidak dikenali:
> ```cmd
> mingw32-make
> ```

Jalankan server:

```cmd
server.exe
```

Jika berhasil, terminal akan menampilkan informasi bahwa server berjalan di:

```text
http://localhost:8080
```

Setelah server aktif, buka file frontend langsung di browser:

```text
Web-TodoList-CPP\web\index.html
```

Atau klik dua kali file `index.html` dari File Explorer.

Frontend akan mengirim request ke backend melalui alamat:

```text
http://localhost:8080
```

Untuk menghentikan server, tekan:

```text
Ctrl+C
```

## 5. Cara Membersihkan Hasil Build

Untuk menghapus file hasil kompilasi `server.exe`, jalankan:

```cmd
make clean
```

Setelah itu program dapat dibuild ulang dengan:

```cmd
make
```

## 6. Panduan Penggunaan Aplikasi

### 6.1 Menambah Tugas

1. Isi kolom `Judul Tugas`.
2. Isi kolom `Kategori`.
3. Klik tombol `Tambah Tugas`.

Jika kategori tidak diisi, backend akan menyimpan kategori default sebagai `-`.

Data tugas baru akan:

- Ditambahkan ke akhir linked list.
- Mendapat ID otomatis.
- Berstatus aktif atau belum selesai.
- Disimpan ke file `data_todo.txt`.

### 6.2 Menandai Tugas Selesai atau Aktif Kembali

Pada daftar tugas, klik checkbox di sebelah kiri tugas.

- Jika checkbox dicentang, tugas menjadi selesai.
- Jika checkbox dilepas, tugas kembali aktif.

Perubahan status langsung disimpan ke `data_todo.txt`.

### 6.3 Menghapus Tugas

Klik tombol hapus pada tugas yang ingin dihapus, lalu konfirmasi melalui modal.

Saat tugas dihapus:

- Tugas dihapus dari linked list.
- Data tugas yang dihapus dimasukkan ke stack undo.
- Data terbaru disimpan ke file.

### 6.4 Undo Hapus

Klik tombol `Undo Hapus` untuk mengembalikan tugas terakhir yang dihapus.

Fitur ini memakai prinsip stack atau LIFO:

```text
Last In, First Out
```

Artinya, tugas yang terakhir dihapus akan menjadi tugas pertama yang dikembalikan.

Catatan: data undo hanya tersedia selama server masih berjalan. Jika server dimatikan, riwayat undo ikut hilang karena stack disimpan di memori.

### 6.5 Mencari Tugas

Gunakan kolom `Cari Tugas`, lalu ketik kata kunci.

Pencarian dilakukan berdasarkan judul tugas. Backend akan mencari semua tugas yang judulnya mengandung kata kunci tersebut.

Pencarian bersifat case-insensitive, sehingga huruf besar dan kecil tidak dibedakan.

### 6.6 Mengurutkan Tugas

Klik tombol `Urutkan Status`.

Program akan mengurutkan daftar tugas agar:

- Tugas aktif atau belum selesai tampil di atas.
- Tugas selesai tampil di bawah.

Sorting menggunakan konsep bubble sort pada linked list.

### 6.7 Melihat Rekomendasi Urutan Kerja

Klik tombol `Rekomendasi Kerja`.

Program akan menampilkan tugas yang belum selesai dalam urutan FIFO:

```text
First In, First Out
```

Artinya, tugas aktif yang lebih dulu ditambahkan akan direkomendasikan lebih dulu untuk dikerjakan.

### 6.8 Menambah Kategori Favorit

Isi kolom kategori favorit, lalu klik `Simpan Favorit`.

Kategori favorit:

- Disimpan dalam array statis.
- Maksimal berjumlah 10 kategori.
- Tidak boleh duplikat.
- Dapat dipakai sebagai pilihan kategori saat menambah tugas.

Catatan: kategori favorit hanya disimpan di memori server. Jika server dimatikan, daftar kategori favorit akan hilang.

### 6.9 Filter Berdasarkan Kategori

Klik badge kategori favorit untuk menampilkan tugas dari kategori tersebut saja.

Klik lagi badge yang sama atau tombol hapus filter untuk kembali menampilkan semua tugas.

## 7. Penyimpanan Data

Data tugas disimpan di file:

```text
data_todo.txt
```

Format penyimpanan setiap baris:

```text
ID|Judul|Kategori|Status
```

Contoh:

```text
1|Belajar linked list|Kuliah|0
2|Mengerjakan laporan|Tugas|1
```

Keterangan status:

- `0`: tugas belum selesai.
- `1`: tugas selesai.

Saat server dijalankan, program akan membaca data dari `data_todo.txt`. Setiap ada perubahan tugas, program akan menyimpan ulang data ke file tersebut.

## 8. Endpoint API

Backend menyediakan REST API berikut.

### 8.1 Mengambil Semua Tugas

```http
GET /api/tasks
```

Response:

```json
[
  {
    "id": 1,
    "title": "Belajar linked list",
    "category": "Kuliah",
    "isCompleted": false
  }
]
```

### 8.2 Menambah Tugas

```http
POST /api/tasks
```

Body:

```json
{
  "title": "Belajar queue",
  "category": "Kuliah"
}
```

Jika berhasil, server mengembalikan tugas yang baru dibuat.

### 8.3 Mengubah Status Tugas

```http
PUT /api/tasks/:id/complete
```

Body:

```json
{
  "isCompleted": true
}
```

Gunakan `true` untuk selesai dan `false` untuk aktif kembali.

### 8.4 Menghapus Tugas

```http
DELETE /api/tasks/:id
```

Jika berhasil:

```json
{
  "success": true
}
```

### 8.5 Undo Hapus Tugas

```http
POST /api/tasks/undo
```

Jika berhasil, server mengembalikan daftar tugas terbaru.

### 8.6 Mengurutkan Tugas

```http
GET /api/tasks/sort
```

Server mengurutkan tugas berdasarkan status, lalu mengembalikan daftar tugas terbaru.

### 8.7 Mencari Tugas

```http
GET /api/tasks/search?q=keyword
```

Contoh:

```http
GET /api/tasks/search?q=belajar
```

Server mengembalikan semua tugas yang judulnya mengandung kata kunci.

### 8.8 Rekomendasi Kerja

```http
GET /api/tasks/recommend
```

Server mengembalikan daftar tugas aktif dalam urutan rekomendasi pengerjaan.

### 8.9 Mengambil Kategori Favorit

```http
GET /api/favorites
```

### 8.10 Menambah Kategori Favorit

```http
POST /api/favorites
```

Body:

```json
{
  "category": "Kuliah"
}
```

## 9. Struktur Data yang Digunakan

### 9.1 Linked List

Struct utama:

```cpp
struct Tasks {
    int id;
    string title;
    string category;
    bool isCompleted;
    Tasks* nextTask;
};
```

Linked list digunakan untuk menyimpan semua tugas. Setiap node menyimpan satu tugas dan pointer ke tugas berikutnya.

Operasi yang menggunakan linked list:

- Menambah tugas.
- Mengubah status tugas.
- Menghapus tugas.
- Menampilkan daftar tugas.
- Searching.
- Sorting.
- Menyimpan data ke file.

### 9.2 Stack

Struct stack:

```cpp
struct StackTask {
    int deleteId;
    string deleteTitle;
    StackTask* lowerHistory;
};
```

Stack digunakan untuk menyimpan riwayat tugas yang dihapus. Fitur ini dipakai oleh `Undo Hapus`.

### 9.3 Queue

Struct queue:

```cpp
struct QueueTask {
    int id;
    string title;
    QueueTask* behindTask;
};
```

Queue digunakan untuk membuat rekomendasi urutan kerja. Tugas yang lebih dulu masuk akan muncul lebih dulu.

### 9.4 Array Statis

Struct kategori favorit:

```cpp
struct FavoriteTask {
    int refId;
    string taskCategory;
};
```

Array statis digunakan untuk menyimpan maksimal 10 kategori favorit.

## 10. Alur Kerja Program

Saat server dijalankan:

1. Program membaca data tugas dari `data_todo.txt`.
2. Server C++ dibuat menggunakan `httplib`.
3. Server membuka endpoint API di port `8080`.
4. Browser membuka `index.html`.
5. JavaScript frontend mengambil data dari API.
6. User melakukan aksi seperti tambah, hapus, cari, sort, atau undo.
7. Frontend mengirim request ke backend.
8. Backend memproses data menggunakan struktur data C++.
9. Backend menyimpan perubahan ke `data_todo.txt`.
10. Frontend menampilkan data terbaru.

## 11. File Penting dan Tanggung Jawabnya

### 11.1 `server.cpp`

Bertugas sebagai penghubung antara frontend dan logic struktur data.

Isi utamanya:

- Membuat server HTTP.
- Mengatur CORS.
- Menyediakan endpoint API.
- Mengubah data linked list menjadi JSON.
- Membaca request dari frontend.
- Memanggil fungsi dari `Tasks.cpp`.

### 11.2 `Tasks.cpp`

Bertugas menjalankan logika utama program.

Fungsi penting:

- `addTask`: menambah tugas ke linked list.
- `deleteTask`: menghapus tugas dan menyimpan riwayat ke stack.
- `restoreDeletedTask`: mengembalikan tugas dari stack.
- `sortTasks`: mengurutkan tugas dengan bubble sort.
- `showWorkRecomendation`: membuat queue rekomendasi.
- `saveTasksToFile`: menyimpan tugas ke file.
- `loadTasksFromFile`: membaca tugas dari file.

### 11.3 `app.js`

Bertugas mengatur interaksi user di browser.

Isi utamanya:

- Mengambil data dari backend.
- Merender daftar tugas.
- Mengirim request tambah, hapus, undo, sort, dan search.
- Mengatur filter kategori.
- Menampilkan pesan sukses atau error.

### 11.4 `index.html`

Bertugas menyusun elemen tampilan.

Bagian penting:

- Form tambah tugas.
- Form pencarian.
- Form kategori favorit.
- Toolbar aksi.
- Daftar tugas.
- Modal konfirmasi hapus.

### 11.5 `style.css`

Bertugas mengatur tampilan aplikasi, termasuk layout, warna, tombol, card, daftar tugas, modal, dan responsive design.

## 12. Troubleshooting

### 12.1 Frontend Menampilkan Error Tidak Bisa Terhubung ke Server

Penyebab:

- Server C++ belum dijalankan.
- Server berhenti.
- Port `8080` sedang dipakai program lain.

Solusi:

```cmd
cd C:\path\ke\Web-TodoList-CPP
mingw32-make
.\server.exe
```

### 12.2 Build Gagal karena `g++` Tidak Ditemukan

Install MinGW untuk Windows:

1. Download dari [winlibs.com](https://winlibs.com/) atau install via [MSYS2](https://www.msys2.org/).
2. Tambahkan path folder `bin` MinGW ke variabel lingkungan `PATH`.
3. Verifikasi dengan menjalankan `g++ --version` di Command Prompt.

Jika perintah `make` tidak ditemukan, gunakan `mingw32-make` sebagai gantinya.

### 12.3 Data Tidak Muncul Saat Server Dijalankan

Periksa file:

```text
data_todo.txt
```

Pastikan format datanya sesuai:

```text
ID|Judul|Kategori|Status
```

### 12.4 Undo Tidak Bisa Setelah Server Dimatikan

Ini adalah perilaku normal. Riwayat undo disimpan di memori, bukan di file.

### 12.5 Kategori Favorit Hilang Setelah Server Dimatikan

Ini juga perilaku normal. Kategori favorit disimpan dalam array statis di memori server dan belum disimpan ke file.

### 12.6 Windows Firewall Memblokir Koneksi

Saat menjalankan `server.exe` untuk pertama kali, Windows Firewall mungkin memunculkan dialog izin akses jaringan. Izinkan akses untuk koneksi `Private network`.

## 13. Catatan Pengembangan

Beberapa hal yang bisa dikembangkan lebih lanjut:

- Menyimpan kategori favorit ke file.
- Menyimpan status dan kategori saat tugas dikembalikan melalui undo.
- Menggunakan parser JSON yang lebih lengkap.
- Menambahkan fitur edit judul dan kategori tugas.
- Menambahkan validasi agar karakter `|` tidak merusak format `data_todo.txt`.
- Menambahkan endpoint untuk menghapus kategori favorit.
- Menyesuaikan teks footer frontend karena data tugas disimpan di `data_todo.txt`, bukan di `localStorage`.

## 14. Ringkasan

Web Todo List adalah aplikasi todo berbasis web dengan backend C++ yang menerapkan konsep struktur data secara langsung. Program ini tidak hanya menampilkan daftar tugas, tetapi juga menunjukkan penggunaan linked list, stack, queue, array statis, searching, sorting, dan file handling dalam satu aplikasi yang dapat digunakan melalui browser.
