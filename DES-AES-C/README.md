## Bản C – Bài nộp chính

### 1. Giới thiệu

Dự án triển khai và kiểm thử các thuật toán mã hóa DES, AES cùng các chế độ hoạt động tương ứng bằng ngôn ngữ C. **Thư mục `DES-AES-C/` là phiên bản chính thức dùng để nộp bài.** Thư mục `DES-AES/` chứa phiên bản Python được xây dựng trước đó nhằm thử nghiệm ý tưởng và đối chiếu kết quả trong quá trình phát triển.

### 2. Biên dịch và chạy chương trình

Yêu cầu: máy tính có trình biên dịch GCC và hỗ trợ môi trường dòng lệnh Linux hoặc tương đương.

Di chuyển vào thư mục mã nguồn C:

```bash
cd DES-AES-C
```

Biên dịch chương trình:

```bash
gcc -std=c99 -Wall -Wextra -pedantic -o mamat src/*.c
```

Chạy chương trình với dữ liệu mặc định:

```bash
./mamat
```

Hoặc truyền một chuỗi bất kỳ làm đầu vào:

```bash
./mamat "chuỗi bất kỳ"
```

Kết quả thực thi và các dữ liệu kiểm thử được ghi vào `output/ket_qua.txt` theo cách chương trình được cài đặt.

### 3. Cấu trúc thư mục

```text
DES-AES-C/
├── src/                  # Mã nguồn C của chương trình
├── output/
│   └── ket_qua.txt       # Kết quả chạy và kiểm thử
└── mamat                 # Tệp thực thi sau khi biên dịch
```

Các tệp `.c` và `.h` trong `src/` chứa phần cài đặt thuật toán, các chế độ mã hóa và những hàm hỗ trợ liên quan. Tệp thực thi `mamat` được tạo ra khi biên dịch và có thể xóa đi rồi biên dịch lại bất cứ lúc nào.

Thư mục `DES-AES/` ở cấp gốc của repository là phiên bản Python thử nghiệm ban đầu; không phải phiên bản chính dùng để nộp.

### 4. Các quyết định thiết kế

- **CBC:** Sử dụng đệm PKCS#7 để dữ liệu được chia thành các khối có kích thước phù hợp với thuật toán. Khi dữ liệu đã đủ khối, vẫn bổ sung một khối đệm theo quy tắc PKCS#7.
- **CTR:** Bộ đếm được biểu diễn bằng toàn bộ khối dữ liệu và tăng thêm 1 theo thứ tự big-endian. Khối cuối có thể ngắn hơn kích thước khối mã hóa; chỉ phần cần thiết của luồng khóa được sử dụng.
- **IV và bộ đếm:** Sử dụng giá trị cố định để kết quả kiểm thử có thể tái lập và đối chiếu. Đây là lựa chọn phục vụ mục đích học tập, không nên áp dụng nguyên trạng cho hệ thống thực tế. Khi sử dụng thật, cần tạo IV hoặc giá trị khởi tạo phù hợp bằng nguồn ngẫu nhiên an toàn và tuân thủ yêu cầu không tái sử dụng giá trị khởi tạo với cùng khóa, đặc biệt đối với CTR.
- **Thư viện:** Chỉ sử dụng `stdio.h` cho các thao tác vào/ra; `stdint.h` và `stddef.h` được dùng để định nghĩa các kiểu số nguyên có kích thước xác định và các kiểu hỗ trợ như `size_t`. Không sử dụng thư viện mã hóa bên ngoài để thay thế phần cài đặt thuật toán của dự án.

### 5. Các vector kiểm chứng

Các trường hợp kiểm thử được đối chiếu với những vector tham chiếu tương ứng. Trạng thái `KHOP` được ghi nhận khi kết quả thực tế của chương trình trùng với kết quả tham chiếu.

| Nội dung kiểm thử | Nguồn tham chiếu | Kết quả |
|---|---|---|
| DES một khối: khóa `133457799BBCDFF1`, bản rõ `0123456789ABCDEF`, bản mã kỳ vọng `85E813540F0AB405` | Sách, Ví dụ 2.35 | KHOP |
| AES-128 một khối: khóa `000102030405060708090A0B0C0D0E0F`, bản rõ `00112233445566778899AABBCCDDEEFF`, bản mã kỳ vọng `69C4E0D86A7B0430D8CDB78070B4C55A` | FIPS 197, mục C.1 | KHOP |
| AES-CBC và AES-CTR với dữ liệu 64 byte | NIST SP 800-38A, mục F.2.1 và F.5.1 | KHOP |
| DES-CBC với dữ liệu 24 byte | FIPS 81 | KHOP |
| Hai ví dụ AES trên bảng, khóa 0, vòng 1; bản rõ kết thúc bằng `...0011` và `...1111` | Ghi chép trong lớp | KHOP |

Các vector trên được sử dụng để kiểm tra tính đúng đắn của phần cài đặt và khả năng đối chiếu với kết quả tham chiếu. Đối với các vector AES-CBC, AES-CTR và DES-CBC, cần giữ nguyên đầy đủ khóa, IV, bản rõ và bản mã tham chiếu trong bộ kiểm thử để có thể xác nhận kết quả một cách độc lập.


