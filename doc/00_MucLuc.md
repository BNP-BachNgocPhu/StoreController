# StoreController — Tài liệu mô tả chức năng

Bộ tài liệu này mô tả **bảy chức năng chính** của khối `StoreController` trong bộ
tăng tốc Gemmini. Mỗi chức năng là một file Markdown độc lập, kèm một file sơ đồ
draw.io cùng tên.

---

## 1. Danh mục tài liệu

| Mã | Chức năng | File mô tả | File sơ đồ | Số sheet |
|---|---|---|---|---|
| — | **Tổng quan hệ thống và Đặc tả cổng** (mục 1 & 2) | `01_TongQuanVaPortSpec.md` | *(2 chỗ chèn hình, chưa có drawio)* | — |
| **F1** | Tiếp nhận và đệm lệnh (`cmd_q`) | `F1_TiepNhanVaDemLenh.md` | `F1_TiepNhanVaDemLenh.drawio` | 1 |
| **F2** | Giải mã và phân loại lệnh | `F2_GiaiMaVaPhanLoaiLenh.md` | `F2_GiaiMaVaPhanLoaiLenh.drawio` | 7 |
| **F3** | Lưu và quản lý cấu hình | `F3_LuuVaQuanLyCauHinh.md` | `F3_LuuVaQuanLyCauHinh.drawio` | 1 |
| **F4** | Máy trạng thái điều khiển trung tâm | `F4_MayTrangThaiDieuKhien.md` | `F4_MayTrangThaiDieuKhien.drawio` | 1 |
| **F5** | Sinh chuỗi địa chỉ và tách lệnh thành nhiều beat | `F5_SinhDiaChiVaTachBeat.md` | `F5_SinhDiaChiVaTachBeat.drawio` | 2 |
| **F6** | Theo dõi hoàn thành và báo về ROB | `F6_TheoDoiHoanThanhVaBaoROB.md` | `F6_TheoDoiHoanThanhVaBaoROB.drawio` | 1 |
| **F7** | Chịu tải ngược, đo hiệu năng và kiểm tra quy tắc thiết kế | `F7_ChiuTaiNguocVaDoHieuNang.md` | `F7_ChiuTaiNguocVaDoHieuNang.drawio` | 2 |

Tổng cộng **8 tài liệu** (1 tổng quan + 7 chức năng), **7 file sơ đồ**, **15 sheet**.

> **Ghi chú.** Ngày 2026-08-10, F2 được bổ sung 6 sheet chi tiết (sheet 2–7),
> mỗi sheet minh hoạ đúng một tiểu mục của phần 3 (theo chân lệnh cấu hình, theo
> chân lệnh mvout, phân loại theo phần bù, nhánh scratchpad, vị trí trong cây ưu
> tiên, trường bit chồng lấn) bên cạnh sheet 1 vốn có (luồng tổng quát).

File `01_TongQuanVaPortSpec.md` chứa mục **1. System Overview & Operation** và mục
**2. Port Specification (IO Summary)** — bảng đặc tả đầy đủ 116 cổng, có đánh dấu
rõ 9 cổng dead logic.

---

## 2. Cách bảy chức năng ghép lại thành một khối

Đọc theo trình tự sau sẽ thấy được toàn bộ đường đi của một lệnh:

| Thứ tự đọc | Chức năng | Vai trò trong vòng đời một lệnh |
|---|---|---|
| 1 | **F1** | Lệnh đi vào, được đệm và **giữ nguyên** ở đầu hàng đợi suốt thời gian thi hành |
| 2 | **F2** | Phân loại: lệnh cấu hình hay lệnh chuyển dữ liệu |
| 3 | **F3** | Nếu là lệnh cấu hình → nạp thanh ghi, xong trong 1 chu kỳ, quay lại bước 1 |
| 4 | **F4** | Nếu là lệnh chuyển dữ liệu → máy trạng thái khởi phát chuỗi thi hành |
| 5 | **F5** | Bung lệnh thành chuỗi yêu cầu DMA, mỗi yêu cầu một cặp địa chỉ |
| 6 | **F7** | Bảo đảm chuỗi đó không mất beat khi kênh DMA nghẽn |
| 7 | **F6** | Song song: đếm phản hồi trở về, báo hoàn thành cho ROB |

Điểm cần nhớ: **F6 chạy song song với F4/F5**, không nối tiếp. Máy trạng thái có
thể đã quay về trạng thái rảnh từ lâu trong khi ô theo dõi vẫn đang đếm.

---

## 3. Quy ước chung của bộ tài liệu

### 3.1 Nguồn RTL và cách trích dẫn

| Hạng mục | Nội dung |
|---|---|
| Nguồn duy nhất | Bốn file SystemVerilog trong `document/StoreController/` |
| Danh sách file | `StoreController.sv` (534 dòng), `Queue2_GemminiCmd.sv` (278 dòng), `DMACommandTracker_1.sv` (136 dòng), `ram_2x274.sv` (35 dòng) |
| Dạng trích dẫn | `<TênFile>.sv:<DÒNG>` hoặc `<TênFile>.sv:<DÒNG_ĐẦU>-<DÒNG_CUỐI>` |
| Không sử dụng | Mã nguồn Chisel (`.scala`) — theo quyết định đã chốt |

Khi trong cùng một đoạn đã nêu rõ tên file, các trích dẫn tiếp theo có thể viết
tắt thành `:<DÒNG>`.

### 3.2 Cấu trúc chuẩn của mỗi tài liệu

| Mục | Nội dung |
|---|---|
| Bảng đầu trang | Mã chức năng, khối hiện thực, file RTL, file sơ đồ, chức năng liên quan |
| 1. Mục đích | Bài toán cần giải, giải thích bằng lời văn thường |
| 2. Điều kiện kích hoạt | Bảng điều kiện kèm biểu thức RTL |
| 3. Mô tả chi tiết hoạt động | Phần chính, chia theo tiểu mục |
| 4. Sơ đồ khối hoạt động | Quy ước hình vẽ + chỗ chèn hình + **bảng đối chiếu sơ đồ ↔ mô tả ↔ RTL** |
| 5. Bảng tín hiệu liên quan | Tên, hướng, độ rộng, dòng khai báo, dòng gán |
| 6. Điểm cần lưu ý | Các quirk và hạn chế |
| 7. Đối chiếu RTL | Bảng kiểm tra từng khẳng định, kèm kết quả mô phỏng ở mục 7.1 |

Mục **4.3 — bảng đối chiếu** là mục bảo đảm yêu cầu *"nội dung mô tả và sơ đồ
phải khớp nhau"*: mỗi khối trên sơ đồ được ánh xạ tới đúng một tiểu mục mô tả và
một vị trí RTL.

### 3.3 Quy ước hình vẽ trong sơ đồ

Toàn bộ sơ đồ tuân theo đúng quy ước của tài liệu
`NPU_Gemmini_LoadController_Doc_v1.3.pdf` (flowchart đơn sắc, không dùng màu):

| Hình | Nền | Ý nghĩa |
|---|---|---|
| Bo tròn hai đầu | `#E8E8E8` | Điểm bắt đầu / điểm kết thúc |
| Chữ nhật | `#FFFFFF` | Một hành động, một phép xử lý |
| Hình thoi | `#FFFFFF` | Một điều kiện rẽ nhánh |
| Hình bình hành | `#FFFFFF` | Dữ liệu vào / dữ liệu ra |
| Chữ nhật cạnh kép | `#F0F0F0` | Tiến trình con, mô tả chi tiết ở chức năng khác |
| Elipse | `#DDDDDD` | Điểm nối, điểm quay lại |
| Chữ nhật nét đứt | `#FBFBFB` | Ghi chú bổ sung |

Nội dung trong mỗi khối được viết ngắn nhất có thể, ở dạng từ khoá; phần giải
thích đầy đủ nằm ở mục 3 của tài liệu tương ứng.

### 3.4 Chỗ chèn hình

Mỗi sơ đồ có một chỗ chèn hình đánh dấu bằng `[CHÈN HÌNH Fx.y]` kèm tên file
draw.io nguồn. Mười lăm chỗ chèn hình trong bộ tài liệu:

| Chỗ chèn | Tài liệu | Nội dung hình |
|---|---|---|
| `[CHÈN HÌNH F1.1]` | F1 | Tiếp nhận và đệm lệnh |
| `[CHÈN HÌNH F2.1]` | F2 | Giải mã và phân loại lệnh — luồng tổng quát |
| `[CHÈN HÌNH F2.2]` | F2 | Theo chân một lệnh cấu hình |
| `[CHÈN HÌNH F2.3]` | F2 | Theo chân một lệnh mvout |
| `[CHÈN HÌNH F2.4]` | F2 | Phân loại theo phần bù và rủi ro đi kèm |
| `[CHÈN HÌNH F2.5]` | F2 | Nhánh scratchpad: ba khác biệt và một tổ hợp hỏng |
| `[CHÈN HÌNH F2.6]` | F2 | Vị trí của `dst_is_spad` trong cây ưu tiên chọn địa chỉ đích |
| `[CHÈN HÌNH F2.7]` | F2 | Trường bit chồng lấn giữa nhánh A và nhánh C |
| `[CHÈN HÌNH F3.1]` | F3 | Lưu và quản lý cấu hình |
| `[CHÈN HÌNH F4.1]` | F4 | Máy trạng thái điều khiển trung tâm |
| `[CHÈN HÌNH F5.1]` | F5 | Vòng sinh chuỗi yêu cầu DMA |
| `[CHÈN HÌNH F5.2]` | F5 | Tính địa chỉ cho một beat |
| `[CHÈN HÌNH F6.1]` | F6 | Theo dõi hoàn thành và báo về ROB |
| `[CHÈN HÌNH F7.1]` | F7 | Đóng băng khi kênh DMA nghẽn |
| `[CHÈN HÌNH F7.2]` | F7 | Đo hiệu năng và kiểm tra quy tắc thiết kế |

---

## 4. Kết quả kiểm chứng

### 4.1 Phương pháp

Mỗi tài liệu được kiểm chứng theo hai lớp độc lập:

| Lớp | Cách làm |
|---|---|
| **Đối chiếu tĩnh** | Mọi trích dẫn `file.sv:dòng` được đọc lại trực tiếp từ mã nguồn và so với nội dung khẳng định trong tài liệu |
| **Kiểm chứng động** | Biên dịch bốn file RTL bằng **Verilator 5.022** và chạy testbench để đo hành vi thực tế |

### 4.2 Kết quả tổng hợp

| Tài liệu | Số trích dẫn RTL | Số khẳng định đối chiếu | Số phép kiểm tra mô phỏng |
|---|---|---|---|
| F1 | 56 | 21 | — |
| F2 | — *(xem ghi chú)* | 20 | — |
| F3 | 93 | 22 | 6 |
| F4 | 36 | 22 | 6 |
| F5 | 85 | 26 | 27 |
| F6 | 51 | 20 | 28 |
| F7 | 48 | 21 | 25 |
| **Tổng** | **369** | **152** | **92** |

Toàn bộ **369 trích dẫn** trỏ đúng nội dung, **152 khẳng định** khớp RTL, và
**92 phép kiểm tra mô phỏng** được ghi trong tài liệu đều cho kết quả đúng như mô tả.

> **Ghi chú về F2.** Ngày 2026-08-10, tài liệu F2 được viết lại theo hướng **tự
> chứa hoàn toàn**: mọi trích dẫn dạng `file.sv:dòng` đã được gỡ bỏ và thay bằng
> mô tả tường minh, bảng và sơ đồ, để người đọc không cần mở mã nguồn vẫn hiểu
> đầy đủ. Việc gỡ trích dẫn **không làm mất phần kiểm chứng**: 20 khẳng định của
> F2 đã được đối chiếu với RTL trước khi viết lại và được rà lại một lần nữa sau
> khi viết lại. Bản có trích dẫn được giữ nguyên tại
> `F2_GiaiMaVaPhanLoaiLenh.md.bak-20260810` để tra cứu khi cần lần ngược về mã
> nguồn.

Các phép kiểm tra này được trích ra từ 5 testbench Verilator (tổng **119 phép
kiểm tra**, 0 lỗi) lưu tại `doc/tb/`; phần không được ghi vào tài liệu là các phép
kiểm tra phụ trợ dùng để thiết lập trạng thái ban đầu cho từng kịch bản.

### 4.3 Kiểm tra tính nhất quán của sơ đồ

| Hạng mục kiểm tra | Kết quả |
|---|---|
| Mọi style hình và đường nối trùng khớp tuyệt đối với template LoadController | 7/7 file đạt |
| Không có khối nào chồng lấn lên khối khác | 15/15 sheet đạt |
| Không có khối nào tràn ra ngoài khổ trang | 15/15 sheet đạt |
| Không có đường nối nào trỏ tới khối không tồn tại | 15/15 sheet đạt |
| Mọi khối trên sơ đồ đều có dòng tương ứng ở bảng 4.3 | 7/7 tài liệu đạt |

---

## 5. Tổng hợp các điểm cần lưu ý toàn khối

Bảng dưới gom các hạn chế và quirk đáng chú ý nhất từ cả bảy tài liệu, xếp theo
mức độ ảnh hưởng.

| # | Nội dung | Chi tiết ở | Mức ảnh hưởng |
|---|---|---|---|
| 1 | **Chỉ một lệnh mvout tại một thời điểm** — khối theo dõi chỉ có một ô | F6 mục 3.3 | Nút thắt thông lượng số một. Đo được: mỗi lần chuyển giao lệnh tốn thêm 2 chu kỳ ngoài thời gian chờ phản hồi |
| 2 | **Assertion `StoreController.sv:243-247` không bao giờ kích hoạt** — điều kiện so sánh một tín hiệu với chính nó | F7 mục 3.4c | Đã chứng minh bằng thực nghiệm: lệnh `funct = 0` với `rs1[1:0] ≠ 2` bị thi hành như mvout mà không có cảnh báo nào |
| 3 | **`bytes_to_read` / `bytes_left` đếm số lượt phản hồi, không đếm byte** | F6 mục 3.5 | Tên trường sai ngữ nghĩa, dễ gây sai sót khi viết mô hình tham chiếu |
| 4 | **Chế độ 1-D mượn trường `pool_size` làm cờ**, không có bit cấu hình riêng | F3 mục 3.5 | Rất dễ nhầm với pooling khi đọc RTL hoặc viết kịch bản kiểm tra |
| 5 | **Mã bỏ qua ghi `0xFFFFFFFF` bảo vệ `acc_scale`** — quên điền sẽ ghi đè âm thầm | F3 mục 3.3a | Lỗi khó phát hiện: dữ liệu vẫn ra, chỉ sai giá trị |
| 6 | **`signal_11` và `signal_14` lệch nhau 1 chu kỳ** với đợt nghẽn ở beat đầu | F7 mục 3.3 | Ảnh hưởng độ chính xác của báo cáo hiệu năng |
| 7 | **`activation` chỉ nhận 2 bit từ lệnh**, bit cao luôn bằng 0 | F3 mục 6 điểm 2 | Không chọn được hàm kích hoạt có mã từ 4 trở lên |
| 8 | **Ba assertion của `StoreController` chỉ tồn tại khi mô phỏng** | F7 mục 6 điểm 3 | Trên silicon không có cơ chế bắt lỗi nào |
| 9 | **Không có cơ chế hết giờ** ở cả pha nghẽn lẫn pha chờ phản hồi | F6 mục 6 điểm 5, F7 mục 6 điểm 5 | Một phản hồi bị mất sẽ làm khối treo vĩnh viễn, không có tín hiệu báo lỗi |
| 10 | **`cmds_0_tag_rob_id` và `cmds_0_bytes_left` không có reset** | F6 mục 3.1 | Không gây lỗi vì bị `cmds_0_valid` khống chế, nhưng waveform trước lệnh đầu tiên sẽ hiện giá trị lạ |
| 11 | **Hằng số 32 nhúng cứng** trong các biểu thức tính mảnh | F5 mục 6 điểm 2 | Đổi bề rộng mảng tính toán phải sinh lại RTL |
| 12 | **`ram_2x274` bị loại khỏi thống kê coverage** (`ram_2x274.sv:2`) | F1 mục 6 điểm 4 | Cần nêu rõ trong phần phạm vi kiểm chứng |
| 13 | **`rs2[28:26]` không được dùng** ở StoreController (khác LoadController) | F2 mục 3.9b | Cần loại bỏ trường này khi tái sử dụng testbench của LoadController |

---

## 6. Hạng mục còn để ngỏ

| # | Nội dung | Ghi chú |
|---|---|---|
| 1 | Chèn ảnh xuất từ các file draw.io vào đúng mười lăm chỗ `[CHÈN HÌNH Fx.y]` | Do người dùng thực hiện |
| 2 | Bổ sung waveform minh hoạ (VCD/GTKWave) cho từng chức năng | Testbench đã có, chỉ cần bật xuất VCD |
| 3 | Số hiệu tài liệu chính thức | Bộ tài liệu này chưa gán số hiệu; báo cáo tổng `StoreController.md` đang đề xuất `SOVRA-DV-SC` |
| 4 | Bảng thuật ngữ dùng chung | Nên tách riêng, đặc biệt cần định nghĩa rõ `bytes_left`, `block`, `beat`, `địa chỉ rác` |
