# StoreController — Phân tích chức năng chính

> **Phạm vi:** Tài liệu này chỉ dựa trên 4 file SystemVerilog trong thư mục
> `document/StoreController/`:
> `StoreController.sv` (534 dòng), `DMACommandTracker_1.sv` (136 dòng),
> `Queue2_GemminiCmd.sv` (278 dòng), `ram_2x274.sv` (35 dòng).
> Mọi trích dẫn có dạng `tên_file.sv:số_dòng`. Không tham chiếu mã nguồn Chisel.
>
> **Mục đích:** Diễn giải các chức năng **chính** của khối bằng lời văn dễ đọc,
> bỏ qua các chi tiết vụn vặt (danh sách cổng đầy đủ, mã ngẫu nhiên hoá thanh
> ghi khi mô phỏng, các trường `status` truyền thẳng…).

---

## 1. StoreController làm gì? — Tóm tắt trong một đoạn

StoreController là **khối phụ trách toàn bộ nhánh "đưa dữ liệu ra ngoài" (mvout)**
của bộ tăng tốc Gemmini. Nó nhận **một lệnh** từ hàng đợi lệnh của bộ xử lý,
rồi tự động **bung lệnh đó thành một chuỗi dài các yêu cầu DMA** — mỗi yêu cầu
lấy một mẩu dữ liệu từ bộ nhớ cục bộ (scratchpad hoặc accumulator) và ghi ra bộ
nhớ ngoài (DRAM). Khối này **không tự cầm dữ liệu**: nó chỉ sinh **địa chỉ và
tín hiệu điều khiển**; phần vận chuyển dữ liệu thật do khối DMA phía sau đảm nhiệm.
Khi tất cả các mẩu đã được DMA xác nhận trả về, StoreController **báo hoàn thành
về ROB** để lệnh được rút khỏi hàng đợi.

Nói ngắn gọn: **một lệnh vào → hàng trăm yêu cầu DMA ra → một tín hiệu hoàn thành về.**

```
                 ┌──────────────────────── StoreController ────────────────────────┐
                 │                                                                  │
  io_cmd  ──────►│ ┌──────────┐   ┌───────────┐   ┌──────────────┐                 │
 (lệnh RoCC)     │ │  cmd_q   │──►│ Giải mã   │──►│ Thanh ghi    │                 │
                 │ │ (2 ngăn) │   │ & phân    │   │ cấu hình     │                 │
                 │ └──────────┘   │ loại lệnh │   │ (12 thanh ghi)│                │
                 │                └───────────┘   └──────┬───────┘                 │
                 │                       │                │                         │
                 │                       ▼                ▼                         │
                 │                 ┌───────────┐   ┌──────────────┐                │
                 │                 │ FSM điều  │──►│ Bộ đếm quét  │                │
                 │                 │ khiển     │◄──│ (6 bộ đếm)   │                │
                 │                 │ (4 trạng  │   └──────┬───────┘                │
                 │                 │  thái)    │          │                         │
                 │                 └─────┬─────┘          ▼                         │
                 │                       │        ┌──────────────────┐              │
                 │                       └───────►│ Sinh yêu cầu DMA │─────────────►│──► io_dma_req
                 │                                │ (vaddr/laddr/... │              │
                 │                                └──────────────────┘              │
                 │                 ┌─────────────┐                                  │
 io_dma_resp ───►│────────────────►│ cmd_tracker │─────────────────────────────────►│──► io_completed
   (phản hồi)    │                 │ (đếm phản   │                                  │    (báo ROB)
                 │                 │  hồi DMA)   │─────────────────────────────────►│──► io_busy
                 │                 └─────────────┘                                  │
                 └──────────────────────────────────────────────────────────────────┘
```

---

## 2. Bảy chức năng chính

### Chức năng 1 — Tiếp nhận và đệm lệnh (`cmd_q`)

**Làm gì:** Nhận lệnh từ bên ngoài qua giao diện bắt tay `valid/ready` và giữ
lệnh đó lại trong suốt thời gian xử lý.

**Hoạt động thế nào:** Khối `Queue2_GemminiCmd` (`StoreController.sv:390`) là một
hàng đợi FIFO **2 ngăn**, mỗi ngăn rộng 274 bit — đủ chứa nguyên vẹn một lệnh
RoCC (mã lệnh, `rs1`, `rs2`, trạng thái đặc quyền của CPU, số hiệu `rob_id`).
Bên trong nó dùng một ô nhớ nhỏ `ram_2x274` (2 dòng × 274 bit) với **ghi đồng bộ,
đọc tổ hợp** (`ram_2x274.sv:15-18` và `:33`) nên lệnh ở đầu hàng đợi đọc ra được
ngay trong cùng chu kỳ, không có độ trễ.

Điểm quan trọng nhất về mặt kiến trúc: **StoreController không sao chép lệnh vào
thanh ghi nội bộ.** Nó đọc thẳng `rs1`/`rs2` từ đầu ra hàng đợi trong suốt quá
trình quét, và chỉ "nhả" lệnh (`io_deq_ready`) đúng vào chu kỳ cuối cùng của
lệnh đó (`StoreController.sv:446`). Nghĩa là hàng đợi vừa đóng vai trò **bộ đệm**,
vừa đóng vai trò **thanh ghi lệnh đang thi hành**. Ngăn thứ hai cho phép hệ thống
nạp sẵn lệnh kế tiếp trong lúc lệnh hiện tại còn đang chạy.

---

### Chức năng 2 — Giải mã và phân loại lệnh

**Làm gì:** Nhìn vào mã lệnh để quyết định đây là lệnh **cấu hình** hay lệnh
**chuyển dữ liệu**, và nếu là chuyển dữ liệu thì đích đến là đâu.

**Hoạt động thế nào:** Chỉ có hai phép kiểm tra, rất gọn:

| Tín hiệu | Điều kiện | Ý nghĩa | Dòng RTL |
|---|---|---|---|
| `DoConfig` | `funct == 0x00` **và** `rs1[1:0] == 2'b10` | Lệnh `CONFIG_STORE` — chỉ nạp tham số, không sinh DMA | `StoreController.sv:225` |
| `dst_is_spad` | `funct == 0x17` | Lệnh mvout có đích là scratchpad thay vì DRAM thông thường | `StoreController.sv:220` |

Mọi lệnh khác (không phải `DoConfig`) đều được coi là lệnh mvout và sẽ khởi động
một chu trình quét đầy đủ. `dst_is_spad` không những đổi giá trị cổng
`io_dma_req_bits_dest` (`:521`) mà còn **đổi hẳn công thức tính địa chỉ đích** —
xem Chức năng 5.

---

### Chức năng 3 — Lưu và quản lý cấu hình

**Làm gì:** Ghi nhớ các tham số dùng chung cho nhiều lệnh mvout liên tiếp, để
mỗi lệnh mvout sau đó không phải mang lại toàn bộ tham số.

**Hoạt động thế nào:** Khi gặp lệnh `CONFIG_STORE` ở trạng thái rảnh, khối bóc
các trường bit từ `rs1`/`rs2` và nạp vào **12 thanh ghi cấu hình**
(`StoreController.sv:309-331`). Toàn bộ việc này xong trong **một chu kỳ duy nhất**,
lệnh cấu hình được rút khỏi hàng đợi ngay và FSM không rời trạng thái rảnh.

Ba nhóm tham số:

- **Nhóm luôn được nạp** (`:310-313`): `stride` (khoảng cách byte giữa hai hàng
  liên tiếp trong DRAM), `activation` (mã hàm kích hoạt), `pool_stride`, `pool_size`.
- **Nhóm `acc_scale`** (`:315-316`): hệ số nhân tỉ lệ 36 bit ghép từ
  `rs1[23:20]` và `rs2[63:32]`. Trường này có một cơ chế đáng chú ý: **nếu
  `rs2[63:32]` bằng `0xFFFFFFFF` thì bỏ qua, giữ nguyên giá trị cũ.** Đây là
  giá trị "canh gác" (sentinel) cho phép phần mềm cấu hình lại các tham số
  pooling mà không vô tình ghi đè hệ số tỉ lệ đang dùng — vì cả hai cùng nằm
  trên `rs2`.
- **Nhóm tham số pooling** (`:321-331`): chỉ được nạp **có điều kiện**. Các
  trường `pool_out_dim`, `pool_orows`, `pool_ocols` được nạp khi `pool_stride`
  hoặc `pool_size` khác 0; các trường `pool_porows`, `pool_pocols`, `pool_upad`,
  `pool_lpad` chỉ nạp khi `pool_stride` khác 0. Nghĩa là một lệnh cấu hình
  "không pooling" sẽ không phá hỏng các tham số pooling đã nạp trước đó.

**Ba chế độ vận hành được suy ra từ cấu hình**, chứ không có bit riêng để chọn:

| Chế độ | Điều kiện | Diễn giải |
|---|---|---|
| Tuyến tính (mvout thường) | `pool_stride == 0` và `pool_size == 0` | Đọc lần lượt từng hàng, ghi ra DRAM cách nhau `stride` byte |
| Khối 1-D (`mvout_1d_enabled`) | `pool_size != 0` **và** `pool_stride == 0` | Đọc tuần tự trong bộ nhớ cục bộ nhưng rải ra DRAM theo lưới 2 chiều |
| Pooling | `pool_stride != 0` | Giảm mẫu 2 chiều (max/avg pooling) ngay trên đường ghi ra |

Chế độ 1-D là một **quirk cần lưu ý**: nó không có trường cấu hình riêng mà
**mượn lại trường `pool_size`** làm cờ báo hiệu (`StoreController.sv:209`). Người
đọc RTL lần đầu rất dễ nhầm chế độ này với pooling.

---

### Chức năng 4 — Máy trạng thái điều khiển trung tâm

**Làm gì:** Điều phối toàn bộ vòng đời của một lệnh mvout, từ lúc nhận đến lúc
phát xong beat DMA cuối cùng.

**Hoạt động thế nào:** Một thanh ghi `control_state` rộng 2 bit
(`StoreController.sv:190`) với 4 trạng thái:

| Giá trị | Tên | Khối làm gì trong trạng thái này |
|---|---|---|
| `00` | **Rảnh** | Chờ lệnh. Nếu là lệnh cấu hình → nạp thanh ghi và ở lại. Nếu là mvout → xin một chỗ ở `cmd_tracker`, đồng thời **phát luôn yêu cầu DMA đầu tiên** |
| `01` | **Chờ beat đầu** | Yêu cầu DMA đầu tiên chưa được chấp nhận (DMA đang bận). Giữ `valid` cao và chờ |
| `10` | **Quét tuyến tính** | Phát các yêu cầu DMA còn lại theo hai bộ đếm `row_counter`/`block_counter` (dùng cho cả chế độ tuyến tính và 1-D) |
| `11` | **Quét pooling** | Phát các yêu cầu DMA còn lại theo bốn bộ đếm lồng nhau |

Vài đặc điểm đáng chú ý trong cách FSM này được viết:

1. **Beat đầu tiên được phát ngay ở trạng thái rảnh**, không đợi sang trạng thái
   quét (`:229`, số hạng đầu tiên của `io_dma_req_valid_0`). Nếu DMA chấp nhận
   ngay trong chu kỳ đó thì FSM nhảy thẳng sang trạng thái quét, bỏ qua `01`
   (`:308`). Trạng thái `01` chỉ tồn tại để **thử lại beat đầu khi DMA bị nghẽn**.
2. **Điều kiện rời trạng thái rảnh gắn với `cmd_tracker`**, không chỉ với sự có
   mặt của lệnh: phải xin được chỗ theo dõi (`alloc_valid & alloc_ready`, `:305`)
   thì mới được đi tiếp.
3. **Kết thúc được phát hiện bằng "tất cả bộ đếm quay về 0"**. Các bộ đếm quét
   là bộ đếm vòng (đếm đến giá trị cực đại rồi tự quay về 0). Vì vậy điều kiện
   phát `io_dma_req` trong hai trạng thái quét là *"còn ít nhất một bộ đếm khác 0"*
   (`:229`), và điều kiện quay về rảnh cũng dựa trên chính sự kiện quay vòng đó
   (`:265-266`). Cách viết này gọn nhưng khiến người đọc RTL khó thấy ngay
   "còn bao nhiêu beat nữa".

---

### Chức năng 5 — Sinh chuỗi địa chỉ và tách lệnh thành nhiều beat

Đây là **chức năng phức tạp và quan trọng nhất** của khối.

**Làm gì:** Biến một lệnh "hãy ghi ma trận `rows × cols` ra địa chỉ X" thành một
chuỗi yêu cầu DMA, mỗi yêu cầu mang một cặp *(địa chỉ trong bộ nhớ cục bộ,
địa chỉ trong DRAM)* khác nhau.

#### 5.1 Tách theo chiều ngang: khái niệm "block"

Đường dữ liệu DMA mỗi lần chỉ chuyển được tối đa **32 phần tử**. Nếu ma trận
rộng hơn, khối chia mỗi hàng thành `blocks = ⌈cols / 32⌉` mảnh
(`StoreController.sv:222`). Trường `io_dma_req_bits_len` cho biết mảnh này dài
bao nhiêu phần tử: **32 với các mảnh giữa, và phần dư `((cols-1) mod 32) + 1`
với mảnh cuối** (`:524`). Trường `io_dma_req_bits_block` (`:525`) cho DMA biết
đây là mảnh thứ mấy.

#### 5.2 Ba công thức tính địa chỉ DRAM (`vaddr`)

Tất cả nằm gọn trong một dòng (`StoreController.sv:514`), tương ứng ba chế độ:

| Chế độ | Công thức `vaddr` | Ghi chú |
|---|---|---|
| `dst_is_spad` | `rs1[31:0] + row_counter × rs1[63:32]` | Cả địa chỉ gốc lẫn bước nhảy đều lấy từ `rs1`, **không dùng thanh ghi `stride`** |
| Pooling hoặc 1-D | `rs1[39:0] + (porow × pool_out_dim + pocol) × stride` | Địa chỉ tính từ **toạ độ điểm ảnh đầu ra** trên lưới 2 chiều rộng `pool_out_dim` |
| Tuyến tính | `rs1[39:0] + row_counter × stride` | Trường hợp thông dụng nhất |

#### 5.3 Địa chỉ bộ nhớ cục bộ (`laddr`) và xử lý vùng đệm (padding)

`laddr` là một bó tín hiệu mô tả chỗ cần đọc trong scratchpad/accumulator:
`is_acc_addr` (đọc từ accumulator hay scratchpad), `accumulate`,
`read_full_acc_row`, và `data[12:0]` (số hiệu hàng).

Ở chế độ tuyến tính/1-D, công thức rất đơn giản:
`data = rs2[12:0] + block_counter × 32 + row_counter` (`:520`) — tức là các mảnh
32 cột của một ma trận rộng được xếp **chồng lên nhau theo chiều dọc** trong bộ
nhớ cục bộ, cách nhau đúng 32 hàng.

Ở chế độ pooling, khối tính toạ độ điểm ảnh đầu vào tương ứng:
```
orow = porow_counter × pool_stride + wrow_counter − pool_upad
ocol = pocol_counter × pool_stride + wcol_counter − pool_lpad
data = rs2[12:0] + orow × pool_ocols + ocol
```
và **đây là chỗ xuất hiện chức năng xử lý padding**: nếu toạ độ vừa tính rơi vào
vùng đệm hoặc vượt ra ngoài ảnh — cụ thể khi
`orow < 0`, `ocol < 0`, `orow ≥ pool_orows`, hoặc `ocol ≥ pool_ocols`
(`StoreController.sv:224`) — thì toàn bộ `laddr` bị ép về **địa chỉ rác**:
`data = 0x1FFF` cùng với các bit `is_acc_addr`, `accumulate`,
`read_full_acc_row`, `garbage_bit` đều bị đẩy lên 1 (`:515-520`). Khối phía sau
nhận ra mẫu bit "toàn 1" này là địa chỉ không hợp lệ và trả về giá trị 0 thay vì
đọc bộ nhớ thật. Nhờ vậy **phép pooling ở rìa ảnh cho kết quả đúng mà không cần
mạch xử lý biên riêng**.

#### 5.4 Sáu bộ đếm quét

| Chế độ | Bộ đếm dùng | Thứ tự lồng (ngoài → trong) |
|---|---|---|
| Tuyến tính | `row_counter`, `block_counter` | `row` → `block`. `block` tăng mỗi beat; `row` chỉ tăng khi `block` chạm mảnh cuối (`:318-319`) |
| 1-D | `row_counter`, `porow_counter`, `pocol_counter` | `row` tăng mỗi beat (đọc tuần tự); `porow`/`pocol` chạy song song để **tính địa chỉ ghi** trên lưới `pool_orows × pool_ocols` (`:340-343`) |
| Pooling | `porow`, `pocol`, `wrow`, `wcol` | `porow` → `pocol` → `wrow` → `wcol`. Hai bộ đếm ngoài duyệt các điểm ảnh **đầu ra**, hai bộ đếm trong duyệt **cửa sổ pooling** `pool_size × pool_size` (`:333-349`) |

Tổng số beat của một lệnh vì thế là:

| Chế độ | Số beat |
|---|---|
| Tuyến tính | `rows × blocks` |
| 1-D | `pool_orows × pool_ocols` |
| Pooling | `pool_porows × pool_pocols × pool_size²` |

#### 5.5 Hai tín hiệu điều khiển pooling gửi kèm mỗi beat

- **`pool_en`** (`:526`) — bật cho **mọi phần tử của cửa sổ pooling trừ phần tử
  đầu tiên** (`wrow = wcol = 0`). Ý nghĩa: phần tử đầu **khởi tạo** giá trị tích
  luỹ, các phần tử sau **gộp vào** giá trị đó.
- **`store_en`** (`:527`) — báo "beat này chốt kết quả, hãy ghi thật ra bộ nhớ".
  Ở chế độ pooling, chỉ bật ở **phần tử cuối cùng của cửa sổ**; ở chế độ tuyến
  tính, bật ở **mảnh cuối cùng của hàng**. Các beat còn lại chỉ gom dữ liệu.

#### 5.6 Truyền tham số hậu xử lý

Hai trường `acc_act` và `acc_scale` được **gắn nguyên vẹn vào mọi yêu cầu DMA**
(`:522-523`). Chúng cho đường đọc accumulator biết cần **áp dụng hàm kích hoạt
và nhân hệ số tỉ lệ** trước khi ghi ra ngoài. Đây là lý do một lệnh mvout từ
accumulator có thể vừa xuất dữ liệu vừa thực hiện lượng tử hoá + kích hoạt trong
cùng một lượt — không cần lệnh riêng.

---

### Chức năng 6 — Theo dõi hoàn thành và báo về ROB (`cmd_tracker`)

**Làm gì:** Biết được khi nào *toàn bộ* các beat của một lệnh đã thực sự tới đích,
để báo lệnh đó đã xong.

**Hoạt động thế nào:** Vấn đề ở đây là **thời điểm phát yêu cầu và thời điểm dữ
liệu tới nơi lệch nhau rất xa**. StoreController có thể phát xong 256 yêu cầu
trong 256 chu kỳ, nhưng phản hồi từ bộ nhớ có thể còn về rải rác hàng nghìn chu
kỳ sau. Khối `DMACommandTracker_1` (`StoreController.sv:500`) giải bài toán này
bằng cách đơn giản: **đếm ngược**.

1. Khi FSM rời trạng thái rảnh, nó nạp vào tracker số hiệu `rob_id` của lệnh và
   **tổng số beat dự kiến** — chính là ba công thức ở mục 5.4, được tính trực
   tiếp tại `StoreController.sv:506`.
2. Mỗi lần `io_dma_resp_valid` lên 1, tracker giảm bộ đếm `bytes_left` đi 1
   (`DMACommandTracker_1.sv:107`).
3. Khi `bytes_left` về 0, tracker phát `io_completed` mang `rob_id` về ROB
   (`DMACommandTracker_1.sv:81, 132`), và giải phóng chỗ khi tín hiệu này được
   nhận.

Hai điểm cần nhớ về khối này:

- **Chỉ có đúng một chỗ theo dõi** (`cmds_0_*`, `DMACommandTracker_1.sv:78-80`),
  và `io_alloc_ready = ~cmds_0_valid` (`:131`). Hệ quả trực tiếp:
  **StoreController chỉ xử lý một lệnh mvout tại một thời điểm** — lệnh kế tiếp
  dù đã nằm sẵn trong `cmd_q` cũng phải chờ lệnh trước nhận đủ phản hồi và báo
  xong. Đây là đặc tính thông lượng quan trọng nhất của khối.
- **Tên trường gây hiểu nhầm:** `bytes_to_read` / `bytes_left` nghe như đếm byte,
  nhưng thực chất đếm **số lượt phản hồi DMA**. Nên ghi rõ điều này trong bảng
  thuật ngữ.

Tín hiệu `io_busy` của cả khối (`StoreController.sv:528`) là phép hoặc của
"còn lệnh trong hàng đợi" và "tracker đang bận", nên nó **bao trùm cả giai đoạn
chờ phản hồi**, không chỉ giai đoạn phát yêu cầu.

---

### Chức năng 7 — Chịu tải ngược, đo hiệu năng và kiểm tra quy tắc thiết kế

**Chịu tải ngược (back-pressure):** Toàn bộ đường phát yêu cầu tuân thủ bắt tay
`valid/ready`. Các bộ đếm quét chỉ nhích lên khi có **một beat thực sự được chấp
nhận** — điều kiện `io_dma_req_ready & io_dma_req_valid` (`StoreController.sv:238`)
xuất hiện trong mọi câu lệnh cập nhật bộ đếm. Nhờ vậy khối có thể đứng yên bao
lâu tuỳ ý khi DMA nghẽn mà không mất hay lặp beat nào.

**Bốn tín hiệu đếm sự kiện hiệu năng** (`:529-532`), tuy nhỏ nhưng rất hữu ích
khi phân tích nút thắt cổ chai:

| Tín hiệu | Điều kiện | Đo cái gì |
|---|---|---|
| `signal_11` | `state == 01` | Số chu kỳ kẹt ở beat đầu tiên |
| `signal_12` | `state == 10` hoặc `11` | Số chu kỳ đang quét thực sự |
| `signal_13` | `pool_stride != 0` | Số chu kỳ đang ở cấu hình pooling |
| `signal_14` | `valid & ~ready` | **Số chu kỳ bị DMA chặn** |

**Ba assertion kiểm tra quy tắc thiết kế** (chỉ hoạt động khi mô phỏng):

| Dòng | Nội dung | Đánh giá |
|---|---|---|
| `:249-253` | Cấm mvout nhiều block khi đang đọc nguyên hàng accumulator | Hợp lệ, kiểm chứng được |
| `:255-259` | Cấm mvout nhiều block khi đang pooling hoặc ở chế độ 1-D | Hợp lệ, kiểm chứng được |
| `:243-247` | So sánh `rs1[1:0]` với **chính nó** | **Assertion chết** — điều kiện `x != x` luôn sai nên không bao giờ bắt được lỗi. Cần ghi vào mục Hạn chế đã biết |

Hai assertion đầu giải thích vì sao ở chế độ pooling và 1-D, `blocks` luôn bằng 1:
đó là **ràng buộc thiết kế có chủ đích**, không phải ngẫu nhiên.

---

## 3. Đi qua một lệnh cụ thể cho dễ hình dung

Giả sử phần mềm muốn ghi một ma trận **8 hàng × 40 cột** từ scratchpad ra DRAM,
mỗi hàng trong DRAM cách nhau 128 byte, không pooling.

| Bước | Điều gì xảy ra |
|---|---|
| 1 | Lệnh `CONFIG_STORE` vào `cmd_q`. FSM ở trạng thái rảnh, nạp `stride = 128`, `pool_stride = 0`, `pool_size = 0`. Lệnh bị rút khỏi hàng đợi ngay trong chu kỳ đó. FSM vẫn rảnh |
| 2 | Lệnh mvout vào `cmd_q` với `rows = 8`, `cols = 40`. Khối tính `blocks = ⌈40/32⌉ = 2` |
| 3 | FSM xin chỗ ở `cmd_tracker`, nạp vào đó `rob_id` và số beat dự kiến `8 × 2 = 16`. Đồng thời phát ngay beat đầu tiên: `block = 0`, `len = 32`, `store_en = 0` |
| 4 | Nếu DMA chấp nhận ngay → sang trạng thái `10`. Nếu không → sang `01` và giữ nguyên yêu cầu cho đến khi được chấp nhận |
| 5 | Beat thứ hai: `block_counter` lên 1 → đây là mảnh cuối của hàng, nên `len = ((40−1) mod 32) + 1 = 8` và `store_en = 1`. Sau beat này `block_counter` quay về 0 và `row_counter` lên 1 |
| 6 | Lặp lại bước 5 cho 7 hàng còn lại. Địa chỉ DRAM mỗi hàng tăng thêm 128 byte; địa chỉ cục bộ tăng theo `row + block × 32` |
| 7 | Sau beat thứ 16, cả `row_counter` và `block_counter` cùng quay về 0 → FSM về trạng thái rảnh và nhả lệnh khỏi `cmd_q` |
| 8 | DMA lần lượt trả về 16 phản hồi. `cmd_tracker` đếm ngược từ 16 xuống 0, rồi phát `io_completed` mang `rob_id`. Chỉ **sau thời điểm này**, một lệnh mvout mới mới được phép khởi động |

---

## 4. Bảng tra nhanh: chức năng ↔ vị trí RTL

| # | Chức năng | Nơi hiện thực chính |
|---|---|---|
| 1 | Đệm và giữ lệnh | `StoreController.sv:390`, `Queue2_GemminiCmd.sv:174-178`, `ram_2x274.sv:15-33` |
| 2 | Giải mã / phân loại | `StoreController.sv:220, 225` |
| 3 | Thanh ghi cấu hình | `StoreController.sv:191-204` (khai báo), `:309-331` (nạp), `:209` (suy ra chế độ 1-D) |
| 4 | FSM điều khiển | `StoreController.sv:190` (thanh ghi), `:297-308` (chuyển trạng thái), `:229` (điều kiện phát) |
| 5 | Sinh địa chỉ / tách beat | `StoreController.sv:514` (`vaddr`), `:515-520` (`laddr` + padding), `:524-525` (`len`/`block`), `:317-349` (bộ đếm) |
| 6 | Theo dõi hoàn thành | `StoreController.sv:500-512`, `DMACommandTracker_1.sv:78-109, 131-134` |
| 7 | Đo hiệu năng / assertion | `StoreController.sv:529-532`, `:243-259` |

---

## 5. Những điểm cần lưu ý khi đọc hoặc kiểm chứng khối này

1. **Một lệnh mvout tại một thời điểm.** Tracker chỉ có một chỗ, nên toàn bộ độ
   trễ vòng đi–về của DMA nằm trên đường tới hạn của thông lượng mvout. Đây là
   ứng viên số một khi cần cải thiện hiệu năng.
2. **Chế độ 1-D mượn trường `pool_size`.** Không có bit cấu hình riêng; rất dễ
   nhầm với pooling khi đọc RTL hoặc khi viết kịch bản kiểm tra.
3. **Giá trị canh gác `0xFFFFFFFF` của `acc_scale`.** Nếu kịch bản kiểm tra cấu
   hình pooling mà quên ghi giá trị này, hệ số tỉ lệ đang dùng sẽ bị ghi đè âm thầm.
4. **`bytes_left` đếm số phản hồi, không đếm byte.** Tên trường không phản ánh
   đúng ngữ nghĩa.
5. **Assertion tại `:243-247` không bao giờ kích hoạt.** Điều kiện so sánh một
   tín hiệu với chính nó. Cần ghi nhận là hạn chế đã biết chứ không được coi khối
   này "đã có assertion bảo vệ" ở điểm đó.
6. **`ram_2x274` đọc tổ hợp, không đồng bộ** (`ram_2x274.sv:33`) và được đánh dấu
   `// VCS coverage exclude_file` (`:2`) — cần nêu rõ trong phần phạm vi coverage
   của báo cáo kiểm chứng.
7. **Trường `activation` chỉ lấy 2 bit từ lệnh** (`rs1[3:2]`) rồi mở rộng thành 3
   bit với bit cao luôn bằng 0 (`StoreController.sv:311`). Trong bản RTL này,
   StoreController không thể chọn các hàm kích hoạt có mã ≥ 4.
