# Kütüphane Yönetim Sistemi (C)

Harici bir veritabanı kullanmadan, tamamen **C** ve kalıcı **CSV** dosyaları ile geliştirilmiş konsol tabanlı **Kütüphane Otomasyon Sistemi**.

## Proje Hakkında

Sistem; öğrenciler, kitaplar, yazarlar, kitap-yazar eşleşmeleri ve ödünç/teslim hareketlerini dinamik bellek yapıları (bağlı listeler ve dinamik diziler) ile yönetir ve her değişiklikte verileri yerel `.csv` dosyalarına otomatik kaydeder. Tüm uygulama durumu global değişken kullanmadan merkezi bir `AppState` yapısı altında tutulur.

## Özellikler

### Öğrenci İşlemleri
- 8 haneli öğrenci numarası doğrulamasıyla öğrenci **ekleme, silme ve güncelleme**
- Öğrenci numarası veya ad-soyad ile öğrenci bilgisi ve kitap hareketlerini görüntüleme
- Henüz kitap teslim etmemiş öğrencileri ve cezalı öğrencileri (`Puan < 100`) listeleme
- Tüm öğrencileri güncel puanlarıyla listeleme
- **Kitap Ödünç Alma / Teslim Etme:**
  - Puanı negatif olan öğrencilere ödünç verme engeli
  - 15 günü aşan geç teslimlerde otomatik **`-10` puan gecikme cezası**

### Kitap İşlemleri
- 13 haneli ISBN doğrulamasıyla kitap **ekleme, silme ve güncelleme** (ödünçte kopyası olan kitap silinemez)
- Kitap eklendiğinde her kopya için otomatik etiket numarası üretimi (`<ISBN>_1`, `<ISBN>_2`, ...)
- Kitap adı ve ISBN'e göre alfabetik sıralı bağlı liste yapısı
- Kitap detaylarında tüm kopyaların (`RAFTA` / `Odunc`) durumunu ve eşleşen yazarları görüntüleme
- Raftaki kitapları ve 15 gün içinde teslim edilmeyen kitapları listeleme
- **Kitap-Yazar eşleştirme** ve mevcut kitabın yazarını güncelleme

### Yazar İşlemleri
- Otomatik artan ID ile yazar **ekleme, silme ve güncelleme** (yazar silindiğinde ilişkili kitap-yazar kayıtları güncellenir)
- Yazar bilgisi ve yazara ait kitapları görüntüleme
- Tüm yazarları sıralı listeleme

## Ekran Görüntüleri

| Ana Menü | Raftaki Kitaplar |
| :---: | :---: |
| <img src="screenshots/main-menu.png" alt="Ana Menü" width="380" /> | <img src="screenshots/books-on-shelf.png" alt="Raftaki Kitaplar" width="380" /> |

| Kitap Detayları ve Kopya Durumları | Teslim Alma ve Gecikme Cezası |
| :---: | :---: |
| <img src="screenshots/book-details.png" alt="Kitap Detayları" width="380" /> | <img src="screenshots/return-and-penalty.png" alt="Gecikme Cezası" width="380" /> |

## Veri Kalıcılığı (CSV Yapısı)

| Dosya | İçerik / Format |
| :--- | :--- |
| `Ogrenciler.csv` | `OgrenciNo,Ad,Soyad,Puan` |
| `Kitaplar.csv` | `KitapAdi,ISBN,Adet` ve altında kopya satırları (`KOPYA,EtiketNo,RAFTA\|OgrenciNo`) |
| `yazarlar.csv` | `YazarID,Ad,Soyad` |
| `KitapYazar.csv` | `ISBN,YazarID` (çoka-çok ilişki tablosu) |
| `OduncIslemleri.csv` | `EtiketNo,OgrenciNo,IslemTipi(0:Odunc/1:Teslim),GG.AA.YYYY` |

## Kurulum ve Çalıştırma

Program çalıştırıldığı dizindeki `.csv` dosyalarını otomatik olarak okur ve günceller.

```bash
# Projeyi klonlayın
git clone https://github.com/Gokaykrks/library-management-system.git
cd library-management-system

# GCC ile derleyin
gcc kutuphane-yonetim-sistemi.c -o kutuphane

# Çalıştırın (Windows: ./kutuphane.exe | Linux/macOS: ./kutuphane)
./kutuphane
```

## Proje Yapısı

```text
library-management-system/
├── kutuphane-yonetim-sistemi.c  # Ana kaynak kod (veri yapıları, menüler ve CSV dosya işlemleri)
├── Kitaplar.csv                 # Kitap ve kopya kayıtları
├── KitapYazar.csv               # Kitap-Yazar eşleşme kayıtları
├── OduncIslemleri.csv           # Ödünç alma ve teslim geçmişi
├── Ogrenciler.csv               # Öğrenci ve puan kayıtları
├── yazarlar.csv                 # Yazar kayıtları
├── screenshots/                 # Uygulama ekran görüntüleri
├── .gitignore                   # Derleme çıktıları ve yerel dosyalar için ignore kuralları
└── README.md                    # Proje dokümantasyonu
```

## Kullanılan Kavramlar ve Teknolojiler

- **Dil:** C (`stdio.h`, `stdlib.h`, `string.h`)
- **Veri Yapıları:** Tek yönlü bağlı listeler (`BookNode`, `AuthorNode`), dinamik diziler (`realloc`), `struct`, `union` (`CopyStatus`), `enum` (`StatusType`) ve fonksiyon işaretçileri (`StudentOp`)
- **Depolama:** CSV tabanlı ilişkisel dosya I/O
