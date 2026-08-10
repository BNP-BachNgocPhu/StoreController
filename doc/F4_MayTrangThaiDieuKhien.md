# F4 — Máy trạng thái điều khiển trung tâm

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F4** |
| Tên chức năng | Máy trạng thái điều khiển trung tâm (Control FSM) |
| Khối hiện thực | Thanh ghi `control_state` (2 bit) + logic chuyển trạng thái trong thân `StoreController` |
| File RTL tham chiếu | `StoreController.sv` |
| Sơ đồ đi kèm | `F4_MayTrangThaiDieuKhien.drawio` |
| Chức năng liên quan | F1 (nhả lệnh), F2 (`DoConfig`), F3 (nhánh cấu hình), F5 (bộ đếm quét), F6 (ô theo dõi), F7 (tải ngược) |

---

## 1. Mục đích

Một lệnh mvout không thể hoàn thành trong một chu kỳ. Nó phải được bung ra thành
một chuỗi dài các yêu cầu DMA, và trong suốt chuỗi đó khối phải nhớ được mình
đang ở giai đoạn nào. Máy trạng thái điều khiển chính là **trí nhớ giai đoạn** đó.

Nó trả lời bốn câu hỏi ở mỗi chu kỳ:

| Câu hỏi | Ý nghĩa |
|---|---|
| Có được nhận lệnh mới không ? | Chỉ ở trạng thái rảnh mới nhận |
| Có được phát yêu cầu DMA không ? | Phụ thuộc trạng thái và giá trị bộ đếm |
| Dùng bộ đếm nào để quét ? | Trạng thái quyết định chọn nhóm bộ đếm tuyến tính hay pooling |
| Đã tới lúc nhả lệnh chưa ? | Chỉ nhả đúng một lần, tại đúng một chu kỳ |

Toàn bộ trí nhớ này chỉ tốn **2 flip-flop**.

---

## 2. Bốn trạng thái

| Mã | Tên đề xuất | Khối làm gì | Yêu cầu DMA có được phát ? |
|---|---|---|---|
| `2'b00` | **IDLE** — rảnh | Đọc lệnh ở đầu hàng đợi, quyết định một trong ba việc: nạp cấu hình, khởi phát lệnh mvout, hoặc tiếp tục chờ | Có — **beat đầu tiên được phát ngay tại đây** |
| `2'b01` | **WAIT** — chờ beat đầu | Giữ nguyên yêu cầu DMA đầu tiên trên bus cho tới khi được chấp nhận | Có — phát **vô điều kiện** |
| `2'b10` | **SWEEP_LINEAR** — quét tuyến tính | Phát các beat còn lại bằng hai bộ đếm `row_counter` / `block_counter`. Dùng cho cả chế độ tuyến tính lẫn chế độ 1-D | Có — khi còn ít nhất một trong hai bộ đếm khác 0 |
| `2'b11` | **SWEEP_POOL** — quét pooling | Phát các beat còn lại bằng bốn bộ đếm lồng nhau | Có — khi còn ít nhất một trong bốn bộ đếm khác 0 |

Thanh ghi `control_state` được khai báo tại `StoreController.sv:190` và được đưa
về `2'h0` khi reset (`StoreController.sv:276`).

Hai bit của mã trạng thái có ý nghĩa riêng, không phải đánh số tuỳ tiện:

| Bit | Ý nghĩa |
|---|---|
| Bit cao = 1 | Đang trong pha quét (`10` hoặc `11`) |
| Bit thấp (khi bit cao = 1) | `0` = quét tuyến tính, `1` = quét pooling |

Chính vì vậy, phép gán chuyển sang pha quét được viết gọn thành
`control_state <= {1'h1, |pool_stride}` (`StoreController.sv:300`, `:308`) —
một biểu thức duy nhất tạo ra cả hai trạng thái `10` và `11`.

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Ba tín hiệu điều kiện then chốt

Mọi chuyển trạng thái đều xoay quanh ba tín hiệu sau:

| Tín hiệu | Nguồn | Ý nghĩa | Vị trí RTL |
|---|---|---|---|
| `_cmd_q_io_deq_valid` | Hàng đợi (F1) | Có lệnh hợp lệ ở đầu hàng | `StoreController.sv:185` |
| `_cmd_tracker_io_alloc_ready` | Khối theo dõi (F6) | Còn ô theo dõi trống | `StoreController.sv:183` |
| `_last_row_T_30` (gọi tắt là **fire**) | Bắt tay với DMA | `io_dma_req_ready & io_dma_req_valid` — một beat vừa được chấp nhận | `StoreController.sv:238` |

Tín hiệu **fire** là quan trọng nhất: nó là **nhịp đập** của toàn bộ khối. Mọi
bộ đếm, mọi chuyển trạng thái trong pha quét đều được gác bởi nó. Khi kênh DMA
nghẽn, fire bằng 0 và toàn bộ khối đóng băng nguyên trạng — chi tiết ở F7.

### 3.2 Trạng thái 00 — IDLE

Ở trạng thái rảnh, khối xét lệnh đầu hàng đợi và rẽ theo ba hướng:

**Hướng 1 — Không có lệnh** (`deq_valid = 0`): không làm gì, ở lại IDLE.

**Hướng 2 — Là lệnh cấu hình** (`DoConfig = 1`): nạp thanh ghi cấu hình, nhả
lệnh, **vẫn ở lại IDLE**. Chi tiết ở F3. Điểm đáng chú ý: nhánh chuyển trạng
thái bị chặn bởi chính số hạng `DoConfig` trong `StoreController.sv:305`.

**Hướng 3 — Là lệnh mvout** (`DoConfig = 0`): đây là hướng phức tạp. Trong cùng
một chu kỳ, khối làm **hai việc song song và độc lập nhau**:

| Việc | Tín hiệu | Điều kiện | Vị trí RTL |
|---|---|---|---|
| Xin một ô theo dõi | `cmd_tracker_io_alloc_valid` | `IDLE & deq_valid & ~DoConfig` | `StoreController.sv:237` |
| Phát yêu cầu DMA đầu tiên | Số hạng đầu của `io_dma_req_valid` | `IDLE & deq_valid & ~DoConfig & alloc_ready` | `StoreController.sv:229` |

Chú ý sự khác biệt tinh tế: **việc xin ô theo dõi không phụ thuộc `alloc_ready`,
nhưng việc phát yêu cầu DMA thì có.** Nghĩa là nếu khối theo dõi đang bận, khối
vẫn giơ tay xin (và bị từ chối), nhưng không phát yêu cầu DMA nào ra ngoài — hợp
lý, vì nếu phát mà không có ô theo dõi thì sẽ không ai đếm được các phản hồi trở về.

Từ đó sinh ra **ba nhánh chuyển trạng thái** (`StoreController.sv:305-308`):

| # | `alloc_ready` | **fire** | Điều gì xảy ra | Trạng thái kế |
|---|---|---|---|---|
| 1 | 0 | *(bằng 0 do bị chặn)* | Không xin được ô theo dõi. Lệnh nằm yên ở đầu hàng đợi, không phát yêu cầu nào | **00** (đứng yên) |
| 2 | 1 | 1 | Chiếm được ô theo dõi **và** beat đầu tiên được DMA nhận ngay trong cùng chu kỳ | **10** hoặc **11** (bỏ qua trạng thái 01) |
| 3 | 1 | 0 | Chiếm được ô theo dõi nhưng DMA đang nghẽn, beat đầu chưa được nhận | **01** |

Nhánh 1 chính là cơ chế nối tiếp hoá lệnh: **StoreController chỉ thi hành một
lệnh mvout tại một thời điểm**. Lý do nằm ở F6 — khối theo dõi chỉ có đúng một ô.

### 3.3 Trạng thái 01 — Chờ beat đầu tiên

Đây là trạng thái đơn giản nhất, chỉ có một nhiệm vụ: **giữ nguyên yêu cầu DMA
đầu tiên trên bus cho tới khi được chấp nhận.**

Trong trạng thái này, `io_dma_req_valid` được khẳng định **vô điều kiện** — số
hạng thứ hai của biểu thức tại `StoreController.sv:229` chỉ gồm đúng một vế
`control_state == 2'h1`. Nói cách khác, **chính mã trạng thái `01` đóng vai trò
phần tử nhớ ghi nhận "đang có một yêu cầu chờ được chấp nhận"**.

Một câu hỏi tự nhiên: nội dung của yêu cầu (địa chỉ, độ dài…) có bị thay đổi
trong lúc chờ không? Câu trả lời là **không**, và điều đó không cần thêm bất kỳ
flip-flop đệm nào, vì cả ba nguồn tạo ra nội dung đó đều bất biến:

| Nguồn | Vì sao bất biến trong trạng thái 01 |
|---|---|
| `rs1`, `rs2` của lệnh | Lệnh vẫn nằm ở đầu hàng đợi — `io_deq_ready` chứa số hạng `~_GEN_13` nên bằng 0 khi ở trạng thái 01 (`StoreController.sv:446`) |
| Các bộ đếm quét | Mọi đường cập nhật đều gác bởi **fire**, mà fire chưa xảy ra (`StoreController.sv:317`, `:332`, `:346`, `:348`) |
| Thanh ghi cấu hình | Chỉ được ghi khi ở IDLE (`StoreController.sv:309`, `:315`, `:321`, `:326`) |

Chuyển trạng thái (`StoreController.sv:298-300`):

| **fire** | Trạng thái kế |
|---|---|
| 0 | **01** (tự lặp, tiếp tục chờ) |
| 1 | **10** hoặc **11**, theo `{1'h1, \|pool_stride}` |

### 3.4 Trạng thái 10 và 11 — Hai pha quét

Hai trạng thái này có cấu trúc giống hệt nhau, chỉ khác ở **nhóm bộ đếm** được
dùng và **điều kiện kết thúc**:

| Hạng mục | Trạng thái 10 | Trạng thái 11 |
|---|---|---|
| Chế độ | Tuyến tính và 1-D | Pooling |
| Bộ đếm dùng | `row_counter`, `block_counter` | `porow_counter`, `pocol_counter`, `wrow_counter`, `wcol_counter` |
| Điều kiện còn phát yêu cầu | `\|{block_counter, row_counter}` | `\|{wcol, wrow, pocol, porow}` |
| Tín hiệu điều kiện kết thúc | `_GEN_15` (`StoreController.sv:265`) | `last_row_1` (`StoreController.sv:266`) |

**Cơ chế "quay về 0" — điểm cần hiểu kỹ.** Các bộ đếm quét là **bộ đếm vòng**:
đếm tới giá trị cực đại rồi tự quay về 0 (chi tiết ở F5). Thiết kế tận dụng
chính sự kiện quay vòng đó làm dấu hiệu kết thúc, thay vì dùng một bộ so sánh
riêng. Vì vậy trong hai trạng thái quét, điều kiện phát yêu cầu là *"còn ít nhất
một bộ đếm khác 0"*.

Điều kiện kết thúc gồm **hai vế nối bằng phép hoặc**:

| Vế | Nội dung | Dùng cho trường hợp nào |
|---|---|---|
| Vế 1 | Bộ đếm đang ở giá trị cuối **và** fire | Trường hợp thông thường — beat cuối vừa được nhận |
| Vế 2 | **Tất cả** bộ đếm đã bằng 0 (không cần fire) | Trường hợp lệnh chỉ có **một beat duy nhất** |

Vế 2 tồn tại vì với lệnh một beat, beat đó đã được phát và chấp nhận ngay tại
trạng thái IDLE, các bộ đếm quay về 0 luôn, nên khi vào trạng thái quét thì
không còn gì để phát. Nếu chỉ có vế 1 thì máy trạng thái sẽ treo vĩnh viễn.

**Hệ quả về số chu kỳ** (suy ra trực tiếp từ hai vế trên):

| Số beat của lệnh | Số chu kỳ FSM chiếm giữ (không kể nghẽn) | Diễn giải |
|---|---|---|
| 1 beat | **2** chu kỳ | 1 chu kỳ ở IDLE (phát beat) + 1 chu kỳ "trống" ở trạng thái quét để nhận ra đã xong |
| N ≥ 2 beat | **N** chu kỳ | 1 chu kỳ ở IDLE + (N−1) chu kỳ ở trạng thái quét, không có chu kỳ thừa |

### 3.5 Nhả lệnh và quay về IDLE xảy ra cùng lúc

Điều kiện nhả lệnh khỏi hàng đợi (`StoreController.sv:446`) và điều kiện quay về
IDLE (`StoreController.sv:302-303`) dùng **đúng cùng một biểu thức**:

| Trạng thái | Biểu thức chung |
|---|---|
| `10` | `_GEN_15` |
| `11` | `last_row_1` |
| `01` | *(luôn bằng 0 — chưa bao giờ nhả ở trạng thái này)* |
| `00` | `deq_valid & DoConfig` — chỉ nhả lệnh cấu hình |

Nhờ dùng chung biểu thức, hai việc này luôn xảy ra đồng thời, không thể lệch pha.
Đây là điểm bảo đảm rằng lệnh **không bao giờ bị nhả sớm** (làm hỏng các beat
còn lại) và cũng **không bao giờ bị giữ muộn** (chặn lệnh kế tiếp).

### 3.6 Bảng chuyển trạng thái đầy đủ

| Trạng thái hiện tại | Điều kiện | Trạng thái kế | Vị trí RTL |
|---|---|---|---|
| `00` | `~deq_valid` | `00` | `StoreController.sv:305` |
| `00` | `deq_valid & DoConfig` | `00` (nạp cấu hình, nhả lệnh) | `StoreController.sv:305`, `:309` |
| `00` | `deq_valid & ~DoConfig & ~alloc_ready` | `00` (đứng yên chờ ô theo dõi) | `StoreController.sv:305` |
| `00` | `deq_valid & ~DoConfig & alloc_ready & ~fire` | `01` | `StoreController.sv:308` |
| `00` | `deq_valid & ~DoConfig & alloc_ready & fire` | `10` nếu `pool_stride = 0`, `11` nếu khác 0 | `StoreController.sv:308` |
| `01` | `~fire` | `01` | `StoreController.sv:298-300` |
| `01` | `fire` | `10` hoặc `11` theo `pool_stride` | `StoreController.sv:300` |
| `10` | `~_GEN_15` | `10` | `StoreController.sv:302` |
| `10` | `_GEN_15` | `00` (nhả lệnh) | `StoreController.sv:302-303`, `:446` |
| `11` | `~last_row_1` | `11` | `StoreController.sv:302` |
| `11` | `last_row_1` | `00` (nhả lệnh) | `StoreController.sv:302-303`, `:446` |

### 3.7 Bốn số hạng của tín hiệu phát yêu cầu DMA

Tín hiệu `io_dma_req_valid` (`StoreController.sv:229`) là phép **hoặc** của bốn
số hạng, mỗi số hạng ứng với một trạng thái:

| # | Số hạng | Trạng thái | Điều kiện phụ |
|---|---|---|---|
| 1 | `~(\|control_state) & deq_valid & ~DoConfig & alloc_ready` | `00` | Phải xin được ô theo dõi |
| 2 | `control_state == 2'h1` | `01` | **Không có** — phát vô điều kiện |
| 3 | `(control_state == 2'h2) & (\|{block_counter, row_counter})` | `10` | Còn bộ đếm khác 0 |
| 4 | `(&control_state) & (\|{wcol, wrow, pocol, porow})` | `11` | Còn bộ đếm khác 0 |

Cấu trúc này cho thấy rõ: **không có trạng thái nào của FSM là "trạng thái chết"**
— ở cả bốn trạng thái đều có khả năng phát yêu cầu, chỉ khác nhau ở điều kiện.

---

## 4. Sơ đồ khối hoạt động

### 4.1 Quy ước hình vẽ

| Hình | Ý nghĩa |
|---|---|
| Bo tròn hai đầu, nền xám nhạt | Điểm bắt đầu / điểm kết thúc |
| Chữ nhật, nền trắng | Một hành động, một trạng thái đang cư trú |
| Hình thoi, nền trắng | Một điều kiện rẽ nhánh |
| Chữ nhật có cạnh kép, nền xám nhạt | Tiến trình con, mô tả chi tiết ở chức năng khác |
| Elipse, nền xám | Điểm nối, điểm quay lại |
| Chữ nhật nét đứt | Ghi chú bổ sung |

### 4.2 Sơ đồ

> **[CHÈN HÌNH F4.1]** — *Sơ đồ hoạt động F4: Máy trạng thái điều khiển trung tâm*
>
> File nguồn draw.io: `F4_MayTrangThaiDieuKhien.drawio`

### 4.3 Đối chiếu sơ đồ với phần mô tả

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU | Bo tròn | — | `StoreController.sv:276` (reset về `00`) |
| Trạng thái 00 — IDLE, chờ lệnh ở đầu hàng đợi | Chữ nhật | 2, 3.2 | `StoreController.sv:190` |
| Có lệnh ? | Thoi | 3.2 hướng 1 | `StoreController.sv:305` |
| Chờ lệnh mới | Chữ nhật | 3.2 hướng 1 | `StoreController.sv:305` |
| ↺ IDLE (nhánh không có lệnh) | Elipse | 3.2 hướng 1 | — |
| Lệnh cấu hình ? | Thoi | 3.2 hướng 2 | `StoreController.sv:225`, `:305` |
| Nạp cấu hình (F3); nhả lệnh | Tiến trình con | 3.2 hướng 2 | `StoreController.sv:309-330`, `:446` |
| ↺ IDLE (nhánh cấu hình) | Elipse | 3.2 hướng 2 | `StoreController.sv:305` |
| Còn ô theo dõi trống ? | Thoi | 3.2 nhánh 1 | `StoreController.sv:183`, `:305` |
| Chờ lệnh trước hoàn tất | Chữ nhật | 3.2 nhánh 1 | `StoreController.sv:305` |
| ↺ IDLE (nhánh hết ô theo dõi) | Elipse | 3.2 nhánh 1 | — |
| Chiếm ô theo dõi + phát yêu cầu DMA ĐẦU TIÊN | Chữ nhật | 3.2 hướng 3 | `StoreController.sv:237`, `:229` |
| DMA nhận ngay ? | Thoi | 3.2 nhánh 2 và 3 | `StoreController.sv:238`, `:308` |
| Trạng thái 01: giữ nguyên yêu cầu | Chữ nhật | 3.3 | `StoreController.sv:229` (số hạng 2), `:298-300` |
| ↺ 01 | Elipse | 3.3 | `StoreController.sv:299` |
| `pool_stride ≠ 0` ? | Thoi | 2, 3.4 | `StoreController.sv:300`, `:308` |
| Trạng thái 10: quét tuyến tính / 1-D (F5) | Tiến trình con | 3.4 | `StoreController.sv:264`, `:265` |
| Trạng thái 11: quét pooling (F5) | Tiến trình con | 3.4 | `StoreController.sv:266` |
| Beat cuối được chấp nhận → nhả lệnh, về IDLE | Chữ nhật | 3.5 | `StoreController.sv:302-303`, `:446` |
| → Lệnh kế tiếp | Bo tròn | 3.5 | — |
| Ghi chú nét đứt | Ghi chú | 2, 3.2, 3.3, 3.4 | `StoreController.sv:229`, `:265`, `:266` |

---

## 5. Bảng tín hiệu liên quan

| Tín hiệu | Loại | Độ rộng | Ý nghĩa | Vị trí RTL |
|---|---|---|---|---|
| `control_state` | Thanh ghi | 2 | Mã trạng thái hiện tại | `StoreController.sv:190` |
| `io_counter_event_signal_11_0` | Dây tổ hợp | 1 | `control_state == 2'h1`; vừa là số hạng của `io_dma_req_valid`, vừa là tín hiệu đếm sự kiện | `StoreController.sv:227` |
| `_io_dma_req_valid_T_6` | Dây tổ hợp | 1 | `control_state == 2'h2` | `StoreController.sv:228` |
| `_GEN_13` / `_GEN_14` | Dây tổ hợp | 1 | Bản sao của hai phép so sánh trên, dùng trong khối tuần tự | `StoreController.sv:263-264` |
| `io_dma_req_valid_0` | Dây tổ hợp | 1 | Tổng hợp 4 số hạng, điều khiển cổng `io_dma_req_valid` | `StoreController.sv:229`, `:513` |
| `cmd_tracker_io_alloc_valid` | Dây tổ hợp | 1 | Xin ô theo dõi | `StoreController.sv:237` |
| `_cmd_tracker_io_alloc_ready` | Dây từ sub-module | 1 | Còn ô theo dõi trống | `StoreController.sv:183`, `:504` |
| `_last_row_T_30` (**fire**) | Dây tổ hợp | 1 | Một beat vừa được DMA chấp nhận | `StoreController.sv:238` |
| `_GEN_15` | Dây tổ hợp | 1 | Điều kiện kết thúc pha quét tuyến tính | `StoreController.sv:265` |
| `last_row_1` | Dây tổ hợp | 1 | Điều kiện kết thúc pha quét pooling | `StoreController.sv:266` |
| `io_dma_req_ready` | Cổng vào | 1 | Kênh DMA sẵn sàng nhận | `StoreController.sv:119` |
| `io_dma_req_valid` | Cổng ra | 1 | Đang trình một yêu cầu DMA hợp lệ | `StoreController.sv:120` |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | Beat đầu tiên được phát **ngay tại IDLE**, không đợi sang trạng thái quét | Tiết kiệm một chu kỳ cho mọi lệnh. Nhưng khiến đường tổ hợp tại IDLE rất dài: từ ô nhớ hàng đợi → giải mã → tính địa chỉ → cổng ra, tất cả trong một chu kỳ |
| 2 | Trạng thái `01` phát yêu cầu **vô điều kiện** | Nếu vì lý do nào đó FSM lọt vào `01` mà không có lệnh hợp lệ ở đầu hàng đợi, khối sẽ phát một yêu cầu DMA rác. Trên thực tế không xảy ra vì `01` chỉ vào được từ IDLE khi đã có lệnh |
| 3 | Điều kiện kết thúc dùng cơ chế "bộ đếm quay về 0" thay vì so sánh trực tiếp | Mã gọn nhưng khó đọc: nhìn RTL không thấy ngay "còn bao nhiêu beat nữa". Khi gỡ lỗi bằng waveform nên quan sát trực tiếp các bộ đếm |
| 4 | Lệnh chỉ có 1 beat tốn thêm đúng 1 chu kỳ | Với khối lượng lệnh mvout nhỏ và nhiều, phần chi phí này đáng kể; cần lưu ý khi ước lượng hiệu năng |
| 5 | Việc xin ô theo dõi và việc phát beat đầu là hai bắt tay **độc lập**, được đánh giá trong cùng một chu kỳ | Sinh ra 3 nhánh chuyển trạng thái từ IDLE thay vì 2. Đây là điểm cần phủ đủ trong kịch bản kiểm tra |
| 6 | Nhả lệnh và quay về IDLE dùng chung biểu thức | Không thể có tình huống "đã về IDLE nhưng lệnh cũ còn ở đầu hàng đợi" |
| 7 | FSM không có trạng thái báo lỗi | Nếu điều kiện kết thúc không bao giờ đúng (ví dụ tham số cấu hình vô lý), khối sẽ treo ở trạng thái quét mà không có cơ chế thoát |

---

## 7. Đối chiếu RTL — bảng kiểm tra

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | `control_state` rộng 2 bit | `StoreController.sv:190` | ĐÚNG |
| 2 | Reset đưa về `2'h0` | `StoreController.sv:276` | ĐÚNG |
| 3 | Có đúng 4 trạng thái được sử dụng | `StoreController.sv:227`, `:228`, `:229` — bốn số hạng ứng với `00`, `01`, `10`, `11` | ĐÚNG |
| 4 | Chuyển sang pha quét viết là `{1'h1, \|pool_stride}` | `StoreController.sv:300`, `:308` | ĐÚNG |
| 5 | `fire = io_dma_req_ready & io_dma_req_valid` | `StoreController.sv:238` | ĐÚNG |
| 6 | Xin ô theo dõi **không** phụ thuộc `alloc_ready` | `StoreController.sv:237` — biểu thức không chứa `alloc_ready` | ĐÚNG |
| 7 | Phát beat đầu **có** phụ thuộc `alloc_ready` | `StoreController.sv:229` — số hạng 1 chứa `_cmd_tracker_io_alloc_ready` | ĐÚNG |
| 8 | Điều kiện rời IDLE là `alloc_valid & alloc_ready` | `StoreController.sv:305` | ĐÚNG |
| 9 | Từ IDLE có 3 nhánh: đứng yên / sang `01` / sang `10`-`11` | `StoreController.sv:305`, `:308` | ĐÚNG |
| 10 | Trạng thái `01` phát yêu cầu vô điều kiện | `StoreController.sv:229` — số hạng 2 chỉ gồm `io_counter_event_signal_11_0` | ĐÚNG |
| 11 | `io_deq_ready` bằng 0 khi ở trạng thái `01` | `StoreController.sv:446` — số hạng `~_GEN_13` | ĐÚNG |
| 12 | Bộ đếm chỉ cập nhật khi có **fire** | `StoreController.sv:317`, `:332`, `:346`, `:348` | ĐÚNG |
| 13 | Thanh ghi cấu hình chỉ ghi khi ở IDLE | `StoreController.sv:309`, `:315`, `:321`, `:326` | ĐÚNG |
| 14 | Trạng thái `01` chuyển đi khi `fire` | `StoreController.sv:298-300` | ĐÚNG |
| 15 | Trạng thái `10` phát yêu cầu khi `\|{block_counter, row_counter}` | `StoreController.sv:229` — số hạng 3 | ĐÚNG |
| 16 | Trạng thái `11` phát yêu cầu khi `\|{wcol, wrow, pocol, porow}` | `StoreController.sv:229` — số hạng 4 | ĐÚNG |
| 17 | `_GEN_15` gồm hai vế nối bằng phép hoặc, vế 2 là "cả hai bộ đếm bằng 0" | `StoreController.sv:265` | ĐÚNG |
| 18 | `last_row_1` gồm hai vế, vế 1 là "cả bốn bộ đếm bằng 0" | `StoreController.sv:266` | ĐÚNG |
| 19 | Điều kiện về IDLE dùng `_GEN_15` cho `10` và `last_row_1` cho `11` | `StoreController.sv:302-303` | ĐÚNG |
| 20 | `io_deq_ready` ở pha quét dùng đúng hai biểu thức đó | `StoreController.sv:446` | ĐÚNG |
| 21 | `io_dma_req_valid` cổng ra lấy từ `io_dma_req_valid_0` | `StoreController.sv:513` | ĐÚNG |
| 22 | `_GEN_13` và `_GEN_14` là bản sao của hai phép so sánh trạng thái | `StoreController.sv:263-264` | ĐÚNG |

**Kết luận kiểm tra:** 22/22 khẳng định khớp với RTL. Sơ đồ
`F4_MayTrangThaiDieuKhien.drawio` có 20 khối chức năng, tất cả đều được đối chiếu
ở bảng mục 4.3.

### 7.1 Kiểm chứng bằng mô phỏng

Các khẳng định về hành vi động (số chu kỳ, thứ tự sự kiện) đã được kiểm chứng
bằng mô phỏng RTL thực tế, không chỉ bằng suy luận trên mã nguồn.

| Hạng mục | Nội dung |
|---|---|
| Công cụ | Verilator 5.022 |
| File biên dịch | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |
| Tuỳ chọn | `--cc --exe --build --public-flat-rw --top-module StoreController` |

**Kết quả các phép kiểm tra liên quan tới F4:**

| Phép kiểm tra | Kịch bản | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|---|
| Lệnh cấu hình không chuyển trạng thái | `funct = 0`, `rs1[1:0] = 2` | `control_state = 00` suốt quá trình | `00` | **PASS** |
| Lệnh cấu hình không phát yêu cầu DMA | như trên | 0 beat | 0 beat | **PASS** |
| Beat đầu tiên phát ngay tại IDLE | `rows = 1`, `cols = 8` | Beat được chấp nhận khi `control_state = 00` | `control_state = 00` | **PASS** |
| Số chu kỳ FSM với lệnh 1 beat | `rows = 1`, `cols = 8` | **2** chu kỳ | 2 | **PASS** |
| Số chu kỳ FSM với lệnh nhiều beat | `rows = 8`, `cols = 40` (16 beat) | **16** chu kỳ | 16 | **PASS** |
| Tổng số beat sinh ra | `rows = 8`, `cols = 40` | 16 | 16 | **PASS** |

Hai dòng "số chu kỳ" ở mục 3.4 vì vậy là **số liệu đo được**, không còn là suy
luận. Kết quả xác nhận: lệnh một beat tốn thêm đúng một chu kỳ so với lệnh nhiều
beat, đúng như phân tích về vế thứ hai của điều kiện kết thúc.
