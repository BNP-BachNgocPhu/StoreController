# F6 — Theo dõi hoàn thành và báo về ROB

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F6** |
| Tên chức năng | Theo dõi hoàn thành và báo về ROB (Completion tracking) |
| Khối hiện thực | Sub-module `DMACommandTracker_1`, instance tên `cmd_tracker` |
| File RTL tham chiếu | `DMACommandTracker_1.sv`, `StoreController.sv` |
| Sơ đồ đi kèm | `F6_TheoDoiHoanThanhVaBaoROB.drawio` |
| Chức năng liên quan | F4 (điều kiện rời IDLE), F5 (số beat dự kiến), F1 (`io_busy`) |

---

## 1. Mục đích

### 1.1 Bài toán cần giải

Khi StoreController phát một yêu cầu DMA và được chấp nhận, **điều đó không có
nghĩa là dữ liệu đã tới nơi**. Yêu cầu mới chỉ được đưa vào hàng đợi của hệ
thống bộ nhớ; dữ liệu thật còn phải đi qua bộ dịch địa chỉ, bus, bộ điều khiển
bộ nhớ ngoài rồi mới thực sự được ghi.

Khoảng cách giữa hai thời điểm này rất lớn:

| Giai đoạn | Thời gian điển hình |
|---|---|
| Phát xong toàn bộ 256 yêu cầu của một lệnh | Khoảng 256 chu kỳ |
| Chờ phản hồi cuối cùng quay về | Có thể hàng nghìn chu kỳ |

Nếu StoreController báo "lệnh xong" ngay sau khi phát xong yêu cầu cuối, bộ xử
lý sẽ tưởng dữ liệu đã nằm trong bộ nhớ và có thể đọc nhầm dữ liệu cũ. Vì vậy
phải có một cơ chế **đợi đủ phản hồi rồi mới báo xong**.

### 1.2 Giải pháp: một bộ đếm ngược

Chức năng F6 giải bài toán trên bằng cách đơn giản nhất có thể — **đếm ngược**:

| Bước | Việc làm |
|---|---|
| 1 | Lúc khởi phát lệnh, nạp vào bộ đếm **tổng số beat dự kiến** cùng với định danh `rob_id` của lệnh |
| 2 | Mỗi khi có một phản hồi từ DMA quay về, trừ bộ đếm đi 1 |
| 3 | Khi bộ đếm về 0, phát tín hiệu hoàn thành mang theo `rob_id` |
| 4 | Sau khi ROB nhận, giải phóng ô theo dõi cho lệnh kế tiếp |

Điểm hay của cách này: tầng theo dõi **chạy hoàn toàn song song và độc lập** với
vòng phát yêu cầu. Máy trạng thái ở F4 có thể đã quay về trạng thái rảnh từ lâu
trong khi ô theo dõi vẫn đang đếm nốt các phản hồi còn lại.

---

## 2. Điều kiện kích hoạt

| Sự kiện | Điều kiện RTL | Vị trí |
|---|---|---|
| Mở ô theo dõi | `io_alloc_valid & ~cmds_0_valid` | `DMACommandTracker_1.sv:99` |
| Trừ bộ đếm | `io_request_returned_valid` | `DMACommandTracker_1.sv:106` |
| Phát tín hiệu hoàn thành | `cmds_0_valid & (cmds_0_bytes_left == 0)` | `DMACommandTracker_1.sv:81` |
| Giải phóng ô | `io_cmd_completed_ready & io_cmd_completed_valid` | `DMACommandTracker_1.sv:103` |

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Cấu tạo: chỉ ba thanh ghi

Toàn bộ khối theo dõi chỉ gồm **ba thanh ghi**, tạo thành **một ô theo dõi duy nhất**:

| Thanh ghi | Độ rộng | Nội dung | Vị trí RTL |
|---|---|---|---|
| `cmds_0_valid` | 1 bit | Ô đang được chiếm hay không | `DMACommandTracker_1.sv:78` |
| `cmds_0_tag_rob_id` | 6 bit | Định danh lệnh trong ROB, để trả lại khi báo xong | `DMACommandTracker_1.sv:79` |
| `cmds_0_bytes_left` | 14 bit | Số phản hồi còn phải chờ | `DMACommandTracker_1.sv:80` |

**Chỉ có `cmds_0_valid` được reset**; hai thanh ghi còn lại không có đường reset
(`DMACommandTracker_1.sv:100-109` — nhánh gán của chúng không nằm dưới điều kiện
`reset`). Điều này không gây lỗi, vì mọi tín hiệu ra đều bị `cmds_0_valid` khống
chế: khi ô chưa được chiếm thì giá trị rác trong hai thanh ghi kia không đi tới đâu.

### 3.2 Ba tín hiệu ra, đều rất đơn giản

| Tín hiệu ra | Biểu thức | Ý nghĩa | Vị trí RTL |
|---|---|---|---|
| `io_alloc_ready` | `~cmds_0_valid` | Còn chỗ để nhận lệnh mới | `DMACommandTracker_1.sv:131` |
| `io_cmd_completed_valid` | `cmds_0_valid & (cmds_0_bytes_left == 0)` | Lệnh đã hoàn tất | `DMACommandTracker_1.sv:81`, `:132` |
| `io_busy` | `cmds_0_valid` | Đang có lệnh chưa hoàn tất | `DMACommandTracker_1.sv:134` |

### 3.3 Giới hạn quan trọng nhất: chỉ một ô theo dõi

Vì `io_alloc_ready = ~cmds_0_valid`, khi ô đang bị chiếm thì **không lệnh mvout
nào khác được khởi phát**. Kết hợp với điều kiện rời trạng thái rảnh ở F4 (phải
xin được ô thì mới đi tiếp), ta có kết luận:

> **StoreController chỉ thi hành một lệnh mvout tại một thời điểm.** Lệnh kế tiếp
> — dù đã nằm sẵn trong hàng đợi — phải chờ lệnh trước nhận **đủ toàn bộ phản
> hồi** và báo xong.

Đây là **đặc tính thông lượng quan trọng nhất của cả khối**. Toàn bộ độ trễ đi
và về của hệ thống bộ nhớ nằm trên đường tới hạn của thông lượng mvout: không có
cơ chế nào cho phép chồng lấn (overlap) giữa pha nhận dữ liệu của lệnh này với
pha phát yêu cầu của lệnh kế.

### 3.4 Tổng số beat dự kiến được tính ở đâu

Giá trị nạp vào bộ đếm không do khối theo dõi tự tính, mà được StoreController
tính sẵn ngay tại chỗ nối (`StoreController.sv:506`), theo ba công thức tuỳ chế độ:

| Chế độ | Công thức |
|---|---|
| Pooling | `pool_porows × pool_pocols × pool_size × pool_size` |
| 1-D | `pool_orows × pool_ocols` |
| Tuyến tính | `số_hàng × blocks` |

Ba công thức này phải **khớp tuyệt đối** với số beat mà F5 thực sự sinh ra. Nếu
lệch, hậu quả rất nghiêm trọng:

| Kiểu lệch | Hậu quả |
|---|---|
| Nạp **thừa** so với số beat thật | Bộ đếm không bao giờ về 0 → lệnh không bao giờ báo xong → toàn bộ khối treo vĩnh viễn |
| Nạp **thiếu** so với số beat thật | Báo xong sớm → ROB tưởng dữ liệu đã sẵn sàng trong khi chưa; các phản hồi thừa quay về sẽ chạm assertion |

### 3.5 Cách trừ bộ đếm và một quirk về tên gọi

Mỗi khi `io_request_returned_valid` lên 1, bộ đếm bị **trừ đúng 1**
(`DMACommandTracker_1.sv:107`), bất kể phản hồi đó mang bao nhiêu byte dữ liệu.

Vì vậy tên trường `bytes_to_read` / `bytes_left` là **tên gọi gây hiểu nhầm**:
chúng không đếm byte mà đếm **số lượt phản hồi**. Cần ghi rõ điều này trong bảng
thuật ngữ của báo cáo để tránh nhầm lẫn khi viết mô hình tham chiếu.

Ngoài ra, thứ tự ưu tiên trong khối tuần tự (`DMACommandTracker_1.sv:106-109`)
đặt phép **trừ** lên trước phép **nạp**: nếu trong cùng một chu kỳ vừa có phản
hồi quay về vừa có yêu cầu mở ô mới, giá trị nạp sẽ bị bỏ qua. Tình huống này
không xảy ra trong vận hành đúng — muốn mở ô thì ô phải đang trống, mà phản hồi
quay về khi ô trống sẽ chạm assertion ở `DMACommandTracker_1.sv:85` — nhưng vẫn
nên nêu ra như một giả định cần được kiểm chứng.

### 3.6 Báo hoàn thành và giải phóng ô

Khi bộ đếm về 0, `io_cmd_completed_valid` lên 1 và giữ nguyên cho tới khi ROB
nhận. Tín hiệu này mang theo `cmds_0_tag_rob_id` — chính là định danh lệnh đã
được lưu lúc mở ô (`DMACommandTracker_1.sv:133`).

Ô chỉ được giải phóng khi bắt tay hoàn tất. Biểu thức cập nhật
(`DMACommandTracker_1.sv:103`) có thể đọc thành:

```
cmds_0_valid ← (không reset) VÀ (không phải vừa bắt tay xong)
                VÀ (vừa được mở, HOẶC đang được chiếm)
```

### 3.7 Hai assertion bảo vệ

| Vị trí | Nội dung kiểm tra | Bắt lỗi gì |
|---|---|---|
| `DMACommandTracker_1.sv:85-90` | Khi có phản hồi quay về thì `cmds_0_valid` phải đang bằng 1 | Phản hồi lạc — quay về khi không có lệnh nào đang bay |
| `DMACommandTracker_1.sv:91-96` | Khi có phản hồi quay về thì `cmds_0_bytes_left` phải khác 0 | Phản hồi thừa — nhiều hơn số beat đã phát |

Hai assertion này chỉ hoạt động khi mô phỏng (nằm trong khối `ifndef SYNTHESIS`,
`DMACommandTracker_1.sv:83`). Ngoài ra còn một assertion đồng thời dạng
`assert__assert` tại `DMACommandTracker_1.sv:102` lặp lại nội dung kiểm tra thứ nhất.

### 3.8 Quan hệ với tín hiệu `io_busy` của cả khối

Tín hiệu bận ở cấp StoreController là phép **hoặc** của hai điều kiện
(`StoreController.sv:528`):

| Số hạng | Nghĩa |
|---|---|
| `_cmd_q_io_deq_valid` | Hàng đợi còn lệnh chưa xử lý xong |
| `_cmd_tracker_io_busy` | Ô theo dõi đang bị chiếm |

Số hạng thứ hai làm cho `io_busy` **bao trùm cả giai đoạn chờ phản hồi**, không
chỉ giai đoạn phát yêu cầu. Đây là điều cần thiết: nếu `io_busy` hạ xuống ngay
khi phát xong, tầng trên có thể tưởng khối đã rảnh hoàn toàn.

---

## 4. Sơ đồ khối hoạt động

### 4.1 Quy ước hình vẽ

| Hình | Ý nghĩa |
|---|---|
| Bo tròn hai đầu, nền xám nhạt | Điểm bắt đầu / điểm kết thúc |
| Chữ nhật, nền trắng | Một hành động, một phép xử lý |
| Hình thoi, nền trắng | Một điều kiện rẽ nhánh |
| Hình bình hành, nền trắng | Dữ liệu vào / dữ liệu ra |
| Elipse, nền xám | Điểm nối, điểm quay lại |
| Chữ nhật nét đứt | Ghi chú bổ sung |

### 4.2 Sơ đồ

> **[CHÈN HÌNH F6.1]** — *Sơ đồ hoạt động F6: Theo dõi hoàn thành và báo về ROB*
>
> File nguồn draw.io: `F6_TheoDoiHoanThanhVaBaoROB.drawio`

### 4.3 Đối chiếu sơ đồ với phần mô tả

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU | Bo tròn | — | `DMACommandTracker_1.sv:103` (reset) |
| Có yêu cầu cấp ô và ô đang trống ? | Thoi | 2, 3.3 | `DMACommandTracker_1.sv:99` |
| `alloc_ready = 0` → chặn lệnh mvout mới | Chữ nhật | 3.3 | `DMACommandTracker_1.sv:131` |
| ↺ | Elipse | 3.3 | — |
| Mở ô theo dõi: ghi ROB id + tổng số beat dự kiến | Chữ nhật | 3.1, 3.4 | `DMACommandTracker_1.sv:104-105`, `:108-109`, `StoreController.sv:505-506` |
| Có phản hồi DMA ? | Thoi | 3.5 | `DMACommandTracker_1.sv:106` |
| Nhánh tự lặp "Chưa: chờ" | Nhánh rẽ | 3.5 | `DMACommandTracker_1.sv:106` |
| Trừ bộ đếm đi 1 | Chữ nhật | 3.5 | `DMACommandTracker_1.sv:107` |
| Bộ đếm = 0 ? | Thoi | 3.6 | `DMACommandTracker_1.sv:81` |
| Báo hoàn thành: gửi ROB id về ROB | Hình bình hành | 3.6 | `DMACommandTracker_1.sv:132-133` |
| ROB nhận ? | Thoi | 3.6 | `DMACommandTracker_1.sv:103` |
| Nhánh tự lặp "Chưa: giữ báo hiệu" | Nhánh rẽ | 3.6 | `DMACommandTracker_1.sv:81` |
| Giải phóng ô (`alloc_ready = 1`) | Chữ nhật | 3.6 | `DMACommandTracker_1.sv:103`, `:131` |
| → Sẵn sàng nhận lệnh kế tiếp | Bo tròn | 3.3 | `StoreController.sv:305` |
| Ghi chú nét đứt | Ghi chú | 3.3, 3.5, 1.2 | `DMACommandTracker_1.sv:107`, `:131` |

> *Cách đọc bảng:* sơ đồ có **13 khối** nhưng bảng có **15 dòng** — hai dòng thừa
> là hai nhánh tự lặp ("Chưa: chờ" và "Chưa: giữ báo hiệu"), vốn là **nhãn trên
> đường nối** chứ không phải khối riêng. Chúng được ghi rõ "Nhánh rẽ" ở cột *Hình*.

---

## 5. Bảng tín hiệu liên quan

### 5.1 Cổng của `DMACommandTracker_1`

| Cổng | Hướng | Độ rộng | Nối tới đâu ở StoreController | Dòng khai báo | Dòng nối |
|---|---|---|---|---|---|
| `io_alloc_valid` | Vào | 1 | `cmd_tracker_io_alloc_valid` | `DMACommandTracker_1.sv:67` | `StoreController.sv:503` |
| `io_alloc_ready` | Ra | 1 | `_cmd_tracker_io_alloc_ready` | `DMACommandTracker_1.sv:68` | `StoreController.sv:504` |
| `io_alloc_bits_tag_rob_id` | Vào | 6 | `rob_id` của lệnh đầu hàng đợi | `DMACommandTracker_1.sv:69` | `StoreController.sv:505` |
| `io_alloc_bits_bytes_to_read` | Vào | 14 | Tổng số beat dự kiến | `DMACommandTracker_1.sv:70` | `StoreController.sv:506` |
| `io_request_returned_valid` | Vào | 1 | `io_dma_resp_valid` (cổng ngoài) | `DMACommandTracker_1.sv:71` | `StoreController.sv:507` |
| `io_cmd_completed_ready` | Vào | 1 | `io_completed_ready` (cổng ngoài) | `DMACommandTracker_1.sv:72` | `StoreController.sv:508` |
| `io_cmd_completed_valid` | Ra | 1 | `io_completed_valid` (cổng ngoài) | `DMACommandTracker_1.sv:73` | `StoreController.sv:509` |
| `io_cmd_completed_bits_tag_rob_id` | Ra | 6 | `io_completed_bits` (cổng ngoài) | `DMACommandTracker_1.sv:74` | `StoreController.sv:510` |
| `io_busy` | Ra | 1 | `_cmd_tracker_io_busy` | `DMACommandTracker_1.sv:75` | `StoreController.sv:511` |

### 5.2 Cổng ngoài liên quan của StoreController

| Cổng | Hướng | Độ rộng | Ý nghĩa | Dòng khai báo |
|---|---|---|---|---|
| `io_dma_resp_valid` | Vào | 1 | Một phản hồi DMA vừa quay về | `StoreController.sv:172` |
| `io_completed_ready` | Vào | 1 | ROB sẵn sàng nhận báo hoàn thành | `StoreController.sv:173` |
| `io_completed_valid` | Ra | 1 | Đang báo một lệnh đã hoàn tất | `StoreController.sv:174` |
| `io_completed_bits` | Ra | 6 | Định danh lệnh đã hoàn tất | `StoreController.sv:175` |
| `io_busy` | Ra | 1 | Khối đang bận | `StoreController.sv:176` |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | **Chỉ một ô theo dõi** | Đây là nút thắt thông lượng số một của khối. Muốn cải thiện phải tăng số ô, kéo theo phải thêm định danh giao dịch vào yêu cầu DMA để biết phản hồi thuộc lệnh nào |
| 2 | `bytes_to_read` / `bytes_left` đếm **số lượt phản hồi**, không đếm byte | Tên trường sai ngữ nghĩa. Rất dễ dẫn tới sai sót khi viết mô hình tham chiếu hoặc đọc waveform |
| 3 | `cmds_0_tag_rob_id` và `cmds_0_bytes_left` **không có reset** | Sau khi bật nguồn, hai thanh ghi mang giá trị không xác định. Không gây lỗi vì bị `cmds_0_valid` khống chế, nhưng khi xem waveform trước lệnh đầu tiên sẽ thấy giá trị lạ — đừng nhầm là lỗi |
| 4 | Công thức tổng số beat phải khớp tuyệt đối với số beat F5 sinh ra | Lệch thừa gây treo vĩnh viễn, lệch thiếu gây báo xong sớm. Đây là hạng mục kiểm chứng bắt buộc cho cả ba chế độ |
| 5 | Không có cơ chế hết giờ (timeout) | Nếu một phản hồi bị mất trên đường về, khối treo vĩnh viễn mà không có tín hiệu báo lỗi nào |
| 6 | Phép trừ được ưu tiên hơn phép nạp trong cùng một chu kỳ | Chỉ an toàn nhờ hai assertion; nếu bỏ assertion khi tổng hợp thì lỗi sẽ diễn ra âm thầm |
| 7 | Bộ đếm rộng 14 bit → tối đa 16383 phản hồi | Chế độ tuyến tính không thể vượt (`63 × 4 = 252`), nhưng chế độ pooling có thể vượt nếu tham số cấu hình bất thường |

---

## 7. Đối chiếu RTL — bảng kiểm tra

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | Khối chỉ có **một** ô theo dõi, gồm 3 thanh ghi | `DMACommandTracker_1.sv:78-80` — không có `cmds_1`, `cmds_2` | ĐÚNG |
| 2 | `io_alloc_ready = ~cmds_0_valid` | `DMACommandTracker_1.sv:131` | ĐÚNG |
| 3 | Điều kiện mở ô là `io_alloc_valid & ~cmds_0_valid` | `DMACommandTracker_1.sv:99` | ĐÚNG |
| 4 | Chỉ `cmds_0_valid` có reset | `DMACommandTracker_1.sv:103` có `~(reset \| …)`; `:104-109` không có nhánh reset | ĐÚNG |
| 5 | `bytes_left` bị trừ đúng 1 mỗi phản hồi | `DMACommandTracker_1.sv:107` | ĐÚNG |
| 6 | Phép trừ ưu tiên hơn phép nạp | `DMACommandTracker_1.sv:106-109` — `if … else if` | ĐÚNG |
| 7 | `io_cmd_completed_valid = cmds_0_valid & bytes_left == 0` | `DMACommandTracker_1.sv:81`, `:132` | ĐÚNG |
| 8 | Tín hiệu hoàn thành mang `cmds_0_tag_rob_id` | `DMACommandTracker_1.sv:133` | ĐÚNG |
| 9 | Ô được giải phóng khi bắt tay hoàn thành | `DMACommandTracker_1.sv:103` | ĐÚNG |
| 10 | `io_busy = cmds_0_valid` | `DMACommandTracker_1.sv:134` | ĐÚNG |
| 11 | Hai assertion bảo vệ, nằm trong `ifndef SYNTHESIS` | `DMACommandTracker_1.sv:83`, `:85-90`, `:91-96` | ĐÚNG |
| 12 | Có thêm một assertion đồng thời | `DMACommandTracker_1.sv:102` | ĐÚNG |
| 13 | Bộ đếm rộng 14 bit | `DMACommandTracker_1.sv:80` — `reg [13:0]` | ĐÚNG |
| 14 | Cổng `io_alloc_bits_bytes_to_read` rộng 14 bit | `DMACommandTracker_1.sv:70` | ĐÚNG |
| 15 | Ba công thức tổng số beat được tính tại chỗ nối | `StoreController.sv:506` | ĐÚNG |
| 16 | `rob_id` lấy từ đầu ra hàng đợi | `StoreController.sv:505` | ĐÚNG |
| 17 | `io_request_returned_valid` nối tới `io_dma_resp_valid` | `StoreController.sv:507` | ĐÚNG |
| 18 | Ba cổng hoàn thành nối thẳng ra ngoài | `StoreController.sv:508-510` | ĐÚNG |
| 19 | `io_busy` của cả khối là phép hoặc hai điều kiện | `StoreController.sv:528` | ĐÚNG |
| 20 | Điều kiện rời IDLE ở F4 phụ thuộc `alloc_ready` | `StoreController.sv:305` | ĐÚNG |

### 7.1 Kiểm chứng bằng mô phỏng

| Hạng mục | Nội dung |
|---|---|
| Công cụ | Verilator 5.022 |
| File biên dịch | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |

**a) Trạng thái sau reset**

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| `cmds_0_valid` | 0 | 0 | **PASS** |
| `io_alloc_ready` | 1 | 1 | **PASS** |
| `io_busy` | 0 | 0 | **PASS** |
| `io_completed_valid` | 0 | 0 | **PASS** |

**b) Vòng đời trọn vẹn một ô theo dõi** — lệnh `rows = 3`, `cols = 8`, `rob_id = 42`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Số beat phát ra | 3 | 3 | **PASS** |
| `bytes_left` ngay sau khi phát xong | 3 | 3 | **PASS** |
| `cmds_0_tag_rob_id` đã lưu | 42 | 42 | **PASS** |
| `cmds_0_valid` khi lệnh đang bay | 1 | 1 | **PASS** |
| `io_alloc_ready` khi ô đang bận | 0 | 0 | **PASS** |
| `io_busy` **vẫn bằng 1** dù FSM đã về IDLE | 1 | 1 | **PASS** |
| `control_state` đã về IDLE | `00` | `00` | **PASS** |
| `bytes_left` sau 1 phản hồi | 2 | 2 | **PASS** |
| `io_completed_valid` sau 1 phản hồi | 0 | 0 | **PASS** |
| `bytes_left` sau 3 phản hồi | 0 | 0 | **PASS** |
| `io_completed_valid` sau 3 phản hồi | 1 | 1 | **PASS** |
| `io_completed_bits` | 42 | 42 | **PASS** |
| `cmds_0_valid` sau khi ROB bắt tay | 0 | 0 | **PASS** |
| `io_alloc_ready` trở lại | 1 | 1 | **PASS** |
| `io_busy` về 0 | 0 | 0 | **PASS** |

Kết quả dòng "`io_busy` vẫn bằng 1 dù FSM đã về IDLE" xác nhận trực tiếp mục 3.8:
hai tầng chạy song song và độc lập.

**c) ROB chưa sẵn sàng nhận** — giữ `io_completed_ready = 0`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| `io_completed_valid` được giữ suốt 8 chu kỳ | 8 | 8 | **PASS** |
| Ô vẫn bị chiếm (`io_alloc_ready = 0`) | 0 | 0 | **PASS** |
| `io_completed_bits` không đổi | 33 | 33 | **PASS** |
| Sau khi ROB nhận, ô được giải phóng | 1 | 1 | **PASS** |

**d) Nối tiếp hoá hai lệnh mvout**

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Lệnh 2 nằm sẵn trong hàng đợi nhưng chưa phát beat nào | 0 beat thêm | 0 beat thêm | **PASS** |
| `io_alloc_ready` bằng 0 khi lệnh 1 chưa hoàn tất | 0 | 0 | **PASS** |
| FSM đứng yên tại IDLE trong lúc chờ | `00` | `00` | **PASS** |
| Sau khi lệnh 1 hoàn tất, lệnh 2 mới chạy | phát đủ beat | phát đủ beat | **PASS** |
| Khoảng trễ giữa lúc báo xong lệnh 1 và beat đầu của lệnh 2 | 2 chu kỳ | 2 chu kỳ | **PASS** |

Dòng cuối lượng hoá cụ thể chi phí của giới hạn "một lệnh tại một thời điểm" ở
mục 3.3: ngoài toàn bộ độ trễ chờ phản hồi, còn thêm **2 chu kỳ** chuyển giao
giữa hai lệnh (1 chu kỳ để bắt tay hoàn thành, 1 chu kỳ để `alloc_ready` lên lại).

**Kết luận kiểm tra:** 20/20 khẳng định khớp với RTL, và 28/28 phép kiểm tra mô
phỏng đều PASS. Sơ đồ `F6_TheoDoiHoanThanhVaBaoROB.drawio` có 12 khối chức năng
và 2 nhánh tự lặp, tất cả đều được đối chiếu ở bảng mục 4.3.
