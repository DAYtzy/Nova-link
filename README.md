# Nova Link

Halaman bio berisi semua tautan, bagian dari ekosistem NOVA WAWA.
Dibuat dengan C++17, Wt, PostgreSQL, CMake, dan Docker.

## Fitur
- Daftar dan login (kata sandi di-hash dengan bcrypt)
- Halaman publik: foto, nama, deskripsi, tombol tautan
- Dashboard: tambah, ubah, hapus, urutkan tautan
- Tema: warna tombol, latar, bentuk tombol
- Tombol "Chat di NOVA WAWA" yang menampilkan ID pengguna

## Struktur
    nova-link/
    ├── CMakeLists.txt   resep build
    ├── Dockerfile       lingkungan build dan jalan
    └── src/
        ├── models.h     bentuk data dan sesi
        └── main.cpp     tampilan, logika, server

## Jalankan di komputer
Butuh Docker. Build pertama lama karena Wt di-compile dari sumber.

    docker network create nova
    docker run -d --name db --network nova -e POSTGRES_PASSWORD=rahasia postgres:16
    docker build -t nova-link .
    docker run --rm --network nova -p 10000:10000 -e DATABASE_URL=postgresql://postgres:rahasia@db:5432/postgres nova-link

Buka http://localhost:10000. Kata sandi `rahasia` hanya untuk percobaan lokal.

## Deploy ke Render
1. Unggah isi folder ini ke GitHub.
2. Buat database: New → PostgreSQL, lalu salin Internal Database URL.
3. Buat layanan: New → Web Service, pilih repository, runtime Docker, region sama dengan database.
4. Isi environment variable `DATABASE_URL`.
5. Klik Deploy.

## Cara pakai
1. Daftar dengan username 3-24 karakter (a-z, 0-9, _) dan kata sandi 8-72 karakter.
2. Isi profil, pilih tema, lalu klik Simpan profil.
3. Tambahkan tautan yang diawali http:// atau https://.
4. Klik "Lihat halaman publik" dan bagikan alamatnya.

## Batasan
- Kode belum di-compile atau dites.
- Login hilang saat halaman di-refresh.
- Tombol chat belum tersambung ke layanan NOVA WAWA.
- Wt berlisensi GPL atau komersial.
