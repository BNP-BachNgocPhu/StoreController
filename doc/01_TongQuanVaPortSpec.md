# StoreController — Tổng quan hệ thống và Đặc tả cổng

| Hạng mục | Nội dung |
|---|---|
| Phạm vi | Mục 1 (System Overview & Operation) và mục 2 (Port Specification) |
| File RTL tham chiếu | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |
| Quy ước trích dẫn | `<TênFile>.sv:<DÒNG>` — không dùng mã nguồn Chisel |
| Tài liệu liên quan | `00_MucLuc.md`, `F1`…`F7` |

---

## 1. System Overview & Operation

### 1.1 Mô tả tổng quan

Bộ tăng tốc tính toán ma trận **Gemmini** được ghép vào lõi RISC-V thông qua giao
tiếp mở rộng RoCC. Bộ xử lý điều khiển Gemmini bằng các lệnh chuyên dụng, mỗi
lệnh mang một mã chức năng `funct` (7 bit) và hai toán hạng `rs1`, `rs2` (mỗi
toán hạng 64 bit).

Trong tập lệnh của Gemmini, nhóm lệnh **MVOUT (Move-Out)** chịu trách nhiệm đưa
dữ liệu **từ bộ nhớ nội bộ ra bộ nhớ ngoài** — ngược chiều với nhóm MVIN. Nguồn
dữ liệu có thể là **scratchpad** (bộ nhớ đệm dữ liệu thô) hoặc **accumulator**
(bộ nhớ tích luỹ kết quả nhân ma trận).

#### a) Chọn nguồn dữ liệu bằng cách nào?

Việc chọn scratchpad hay accumulator **do phần mềm quyết định trong chính lệnh
MVOUT**, thông qua **đúng một bit**:

| Hạng mục | Nội dung |
|---|---|
| Bit điều khiển trong lệnh | **`rs2[31]`** của lệnh MVOUT |
| Cổng ra tương ứng | **`io_dma_req_bits_laddr_is_acc_addr`** |
| Biểu thức RTL | `io_dma_req_bits_laddr_is_acc_addr = _GEN_9 \| rs2[31]` (`StoreController.sv:515`) |
| Ý nghĩa | `0` = đọc từ **scratchpad**; `1` = đọc từ **accumulator** |
| Phạm vi tác dụng | Cố định cho **cả lệnh** — mọi beat của cùng một lệnh đều mang cùng giá trị |

Ba cổng khác chỉ có ý nghĩa khi nguồn là accumulator, cũng lấy thẳng từ lệnh:

| Cổng ra | Bit nguồn | Ý nghĩa | Vị trí RTL |
|---|---|---|---|
| `io_dma_req_bits_laddr_accumulate` | `rs2[30]` | Cộng dồn vào giá trị sẵn có thay vì ghi đè | `StoreController.sv:516` |
| `io_dma_req_bits_laddr_read_full_acc_row` | `rs2[29]` | Đọc nguyên một hàng accumulator ở độ rộng đầy đủ | `StoreController.sv:232`, `:517` |
| `io_dma_req_bits_acc_act` / `io_dma_req_bits_acc_scale` | Thanh ghi cấu hình | Hàm kích hoạt và hệ số nhân tỉ lệ áp lên dữ liệu trên đường ra | `StoreController.sv:522-523` |

> **Một ngoại lệ quan trọng — `is_acc_addr = 1` không phải lúc nào cũng nghĩa là
> "đọc từ accumulator".** Số hạng `_GEN_9` trong biểu thức trên là điều kiện
> *"đang pooling và toạ độ rơi ra ngoài ảnh"* (`StoreController.sv:231`). Khi điều
> kiện đó đúng, cả bốn cờ `is_acc_addr`, `accumulate`, `read_full_acc_row`,
> `garbage_bit` **đều bị đẩy lên 1** và `laddr_data` bị ép về `0x1FFF` — đó là mẫu
> bit **"địa chỉ rác"** báo cho khối phía sau trả về giá trị 0 thay vì đọc bộ nhớ
> thật (chi tiết ở F5 mục 3.6).
>
> **Đo được:** với một lệnh có `rs2[31] = 0` (nguồn là scratchpad) chạy ở chế độ
> pooling có đệm `upad = lpad = 1`, mô phỏng cho thấy **7 trên 16 beat vẫn có
> `is_acc_addr = 1`** — đó là các beat rơi vào vùng đệm, không phải beat đọc
> accumulator.

#### b) "Lệnh khối quy mô lớn" và "chuỗi yêu cầu ghi tuần tự" là gì?

**`StoreController` là khối điều phối DMA phần cứng chuyên dụng cho toàn bộ nhóm
lệnh MVOUT.** Nhiệm vụ cốt lõi của nó là dịch một **lệnh khối quy mô lớn** thành
một **chuỗi dài các yêu cầu ghi bộ nhớ tuần tự**. Hai cụm từ đó có nghĩa cụ thể
như sau:

| Cụm từ | Cụ thể là gì | Đo được |
|---|---|---|
| **Lệnh khối quy mô lớn** | **Một** lần bắt tay trên `io_cmd` (`io_cmd_valid & io_cmd_ready`), mang theo `rs2[53:48]` = số hàng (6 bit → tối đa **63**) và `rs2[38:32]` = số cột (7 bit → tối đa **127**). Một lệnh duy nhất vì thế mô tả được tới **63 × 127 = 8001 phần tử** | Mô phỏng lệnh `rows = 63`, `cols = 127`: tổng số phần tử chuyển đi đúng **8001** |
| **Chuỗi yêu cầu ghi tuần tự** | **N** lần bắt tay trên `io_dma_req` (`io_dma_req_valid & io_dma_req_ready`). Mỗi lần gọi là một **beat**, mang tối đa 32 phần tử (`io_dma_req_bits_len` ∈ 1…32) | Cùng lệnh trên sinh đúng **252 beat** = `63 hàng × 4 mảnh` |

Số beat `N` được tính theo ba công thức tuỳ chế độ (`StoreController.sv:506`):

| Chế độ | Số beat `N` |
|---|---|
| Tuyến tính | `số_hàng × ⌈số_cột / 32⌉` |
| Khối 1-D | `pool_orows × pool_ocols` |
| Pooling | `pool_porows × pool_pocols × pool_size²` |

Tóm lại vòng đời một lệnh:

> Một lần bắt tay `io_cmd` vào → **N** lần bắt tay `io_dma_req` ra → **N** xung
> `io_dma_resp_valid` về → **một** lần bắt tay `io_completed` ra.

#### c) "Địa chỉ và tín hiệu điều khiển" gồm những signal nào?

Cần nhấn mạnh: **khối này không vận chuyển dữ liệu**. Nó chỉ sinh ra **địa chỉ và
tín hiệu điều khiển**; việc đọc dữ liệu từ bộ nhớ nội bộ và ghi ra bộ nhớ ngoài
do khối DMA phía sau đảm nhiệm. Trên toàn bộ 116 cổng của khối, **không có cổng
nào mang dữ liệu ma trận**.

Cụ thể, mỗi yêu cầu DMA là một gói **240 bit** trải trên **51 cổng
`io_dma_req_bits_*`**, chia làm bốn nhóm:

| Nhóm | Số cổng | Số bit | Các signal | Vai trò |
|---|---|---|---|---|
| **Địa chỉ** | 7 | 69 | `io_dma_req_bits_vaddr` (40b) — địa chỉ **đích** trong bộ nhớ ngoài<br>`io_dma_req_bits_laddr_data` (13b) — chỉ số hàng **nguồn** trong bộ nhớ nội bộ<br>`io_dma_req_bits_laddr_is_acc_addr` (1b) — chọn không gian địa chỉ nguồn<br>`io_dma_req_bits_laddr_accumulate` (1b)<br>`io_dma_req_bits_laddr_read_full_acc_row` (1b)<br>`io_dma_req_bits_laddr_garbage` (12b)<br>`io_dma_req_bits_laddr_garbage_bit` (1b) | Cho biết **lấy dữ liệu ở đâu** và **ghi tới đâu** |
| **Điều khiển truyền tải** | 5 | 27 | `io_dma_req_bits_len` (16b) — số phần tử của beat này<br>`io_dma_req_bits_block` (8b) — chỉ số mảnh 32 phần tử<br>`io_dma_req_bits_dest` (1b) — đích là scratchpad<br>`io_dma_req_bits_pool_en` (1b) — gộp vào giá trị tích luỹ<br>`io_dma_req_bits_store_en` (1b) — chốt kết quả, ghi thật | Cho biết **chuyển bao nhiêu** và **beat này có ghi thật hay chỉ gom** |
| **Tham số hậu xử lý** | 2 | 39 | `io_dma_req_bits_acc_act` (3b)<br>`io_dma_req_bits_acc_scale` (36b) | Hàm kích hoạt và hệ số tỉ lệ áp lên dữ liệu đọc từ accumulator |
| **Truyền thẳng** | 37 | 105 | `io_dma_req_bits_status_*` | Trạng thái đặc quyền CPU, chuyển nguyên khối cho tầng dịch địa chỉ |
| **Tổng** | **51** | **240** | | |

Cộng thêm hai dây bắt tay `io_dma_req_valid` (ra) và `io_dma_req_ready` (vào).

**Điểm chốt:** trong 240 bit đó **không có bit dữ liệu ma trận nào** — không có
cổng nào tên `data`, `payload` hay tương tự mang giá trị phần tử. Khối chỉ nói
*"hãy lấy 32 phần tử ở hàng X của scratchpad và ghi ra địa chỉ Y"*; việc lấy và
ghi thuộc về khối DMA.

> **Ghi chú về mức độ chắc chắn:** bốn file RTL trong phạm vi tài liệu này chứng
> minh được **giá trị và điều kiện** của từng cổng nêu trên. Riêng *tác dụng của
> chúng ở phía sau* — ví dụ `acc_act`/`acc_scale` được áp lên đường đọc
> accumulator, hay mẫu `0x1FFF` được hiểu là địa chỉ không hợp lệ — là **suy luận
> từ tên gọi và ngữ cảnh Gemmini**, không nằm trong bốn file này.

**Ba chế độ quét** được khối hỗ trợ, phân biệt bằng giá trị hai thanh ghi cấu
hình chứ không bằng mã lệnh riêng:

| Chế độ | Điều kiện | Khối làm gì |
|---|---|---|
| **Tuyến tính** | `pool_stride = 0` và `pool_size = 0` | Ghi lần lượt từng hàng ra bộ nhớ ngoài, hai hàng liên tiếp cách nhau `stride` byte |
| **Khối 1-D** | `pool_size ≠ 0` và `pool_stride = 0` | Đọc tuần tự trong bộ nhớ nội bộ nhưng rải ra bộ nhớ ngoài theo lưới 2 chiều |
| **Pooling** | `pool_stride ≠ 0` | Giảm mẫu 2 chiều (max/average pooling) ngay trên đường ghi ra, kèm xử lý vùng đệm ở rìa ảnh |

**Ba đặc tính vận hành quan trọng nhất** (chi tiết ở các tài liệu F1–F7):

| # | Đặc tính | Ý nghĩa |
|---|---|---|
| 1 | **Chỉ một lệnh MVOUT tại một thời điểm** | Khối theo dõi lệnh chỉ có đúng một ô. Lệnh kế tiếp phải chờ lệnh trước nhận đủ toàn bộ phản hồi từ bộ nhớ. Đây là nút thắt thông lượng số một |
| 2 | **Lệnh được giữ nguyên tại đầu hàng đợi trong suốt quá trình thi hành** | Khối không sao chép lệnh sang thanh ghi riêng; mọi phép tính địa chỉ đọc thẳng `rs1`/`rs2` từ hàng đợi. Nhờ vậy tiết kiệm hơn 100 flip-flop |
| 3 | **Tách rời pha phát yêu cầu và pha nhận phản hồi** | Máy trạng thái có thể đã quay về trạng thái rảnh từ lâu trong khi khối theo dõi vẫn đang đếm nốt các phản hồi còn lại |

**Ánh xạ sang bảy tài liệu chức năng:**

| Chức năng | Nội dung | Tài liệu |
|---|---|---|
| F1 | Tiếp nhận và đệm lệnh | `F1_TiepNhanVaDemLenh.md` |
| F2 | Giải mã và phân loại lệnh | `F2_GiaiMaVaPhanLoaiLenh.md` |
| F3 | Lưu và quản lý cấu hình | `F3_LuuVaQuanLyCauHinh.md` |
| F4 | Máy trạng thái điều khiển trung tâm | `F4_MayTrangThaiDieuKhien.md` |
| F5 | Sinh chuỗi địa chỉ và tách lệnh thành nhiều beat | `F5_SinhDiaChiVaTachBeat.md` |
| F6 | Theo dõi hoàn thành và báo về ROB | `F6_TheoDoiHoanThanhVaBaoROB.md` |
| F7 | Chịu tải ngược, đo hiệu năng, kiểm tra quy tắc thiết kế | `F7_ChiuTaiNguocVaDoHieuNang.md` |

### 1.2 Vị trí trong hệ thống

> **[CHÈN HÌNH 1]** — *Vị trí của StoreController trong cụm điều khiển Gemmini*

`StoreController` là một trong các khối điều khiển thực thi của Gemmini, đứng
**sau tầng phát lệnh** và **trước khối DMA**. Nó trao đổi với phần còn lại của hệ
thống qua **đúng bốn giao tiếp**, tất cả đều có thể xác minh trực tiếp từ danh
sách cổng:

| # | Giao tiếp | Kiểu | Chiều | Vai trò | Dòng khai báo |
|---|---|---|---|---|---|
| 1 | `io_cmd` | Decoupled (`valid`/`ready`) | Vào | Nhận lệnh MVOUT hoặc lệnh cấu hình, kèm định danh `rob_id` | `StoreController.sv:67-118` |
| 2 | `io_dma_req` | Decoupled (`valid`/`ready`) | Ra | Phát từng yêu cầu ghi tới khối DMA | `StoreController.sv:119-171` |
| 3 | `io_dma_resp` | Chỉ có `valid` | Vào | Nhận báo hiệu mỗi khi một yêu cầu đã hoàn tất | `StoreController.sv:172` |
| 4 | `io_completed` | Decoupled (`valid`/`ready`) | Ra | Báo cho ROB biết cả lệnh đã xong, trả lại `rob_id` | `StoreController.sv:173-175` |

Ngoài bốn giao tiếp trên còn hai nhóm tín hiệu phụ trợ: `io_busy` (báo bận, một
bit) và bốn tín hiệu đếm sự kiện hiệu năng.

Điểm cần chú ý về **hình dạng giao tiếp**: `io_dma_resp` **chỉ có `valid`, không
có `ready` và không có trường dữ liệu nào**. Nghĩa là khối này **không thể từ
chối** một phản hồi, và mỗi xung `valid` được tính là đúng một lượt hoàn tất —
đây chính là lý do bộ đếm ngược ở F6 trừ đúng 1 mỗi lần, bất kể phản hồi mang
bao nhiêu byte.

> **Ghi chú nguồn:** tên các khối ở hai đầu (tầng phát lệnh phía trên, khối DMA
> phía dưới) không thể suy ra từ bốn file RTL trong phạm vi tài liệu này — bốn
> file đó chỉ cho biết *hình dạng* của giao tiếp. Việc lệnh MVOUT được cấp phát
> và phát tới đây bởi **ReservationStation**, cùng cấp với `LoadController` và
> `ExecuteController`, được lấy từ tài liệu
> `NPU_Gemmini_LoadController_Doc_v1.3.pdf` mục 1.2 và từ báo cáo
> `StoreController.md` mục 1.1.

### 1.3 Sub-module Summary

> **[CHÈN HÌNH 2]** — *Cấu trúc phân cấp bên trong StoreController*

`StoreController` có **đúng hai instance sub-module trực tiếp**. Một trong hai
lại chứa thêm một sub-module lá, nên cây phân cấp có tổng cộng **ba module** nằm
dưới khối đỉnh:

```
StoreController
├── cmd_q        : Queue2_GemminiCmd        (StoreController.sv:390)
│   └── ram_ext  : ram_2x274                (Queue2_GemminiCmd.sv:214)
└── cmd_tracker  : DMACommandTracker_1      (StoreController.sv:500)
```

| # | Module | Instance | Vai trò | Dung lượng | File | Dòng khởi tạo |
|---|---|---|---|---|---|---|
| 1 | `Queue2_GemminiCmd` | `cmd_q` | Hàng đợi lệnh vào; đồng thời đóng vai trò thanh ghi giữ lệnh đang thi hành | **2 ô × 274 bit** | `Queue2_GemminiCmd.sv` (278 dòng) | `StoreController.sv:390` |
| 2 | `ram_2x274` | `ram_ext` | Ô nhớ lá của hàng đợi: ghi đồng bộ, **đọc tổ hợp (độ trễ 0 chu kỳ)** | **2 dòng × 274 bit** | `ram_2x274.sv` (35 dòng) | `Queue2_GemminiCmd.sv:214` |
| 3 | `DMACommandTracker_1` | `cmd_tracker` | Đếm ngược số phản hồi DMA, báo hoàn thành về ROB | **1 ô theo dõi** (3 thanh ghi) | `DMACommandTracker_1.sv` (136 dòng) | `StoreController.sv:500` |

Hai lưu ý về các sub-module:

| Nội dung | Chi tiết |
|---|---|
| `ram_2x274` bị **loại khỏi thống kê coverage** | Đánh dấu `// VCS coverage exclude_file` tại `ram_2x274.sv:2`. Cần nêu rõ trong phần phạm vi kiểm chứng |
| `DMACommandTracker_1` chỉ có **một ô theo dõi** | Ba thanh ghi `cmds_0_valid` / `cmds_0_tag_rob_id` / `cmds_0_bytes_left` (`DMACommandTracker_1.sv:78-80`); không có `cmds_1`, `cmds_2` |

**Phần còn lại của khối là logic thuần**, khai báo trực tiếp trong thân
`StoreController` chứ không phải sub-module riêng:

| Khối chức năng nội bộ | Hiện thực | Vị trí RTL | Tài liệu |
|---|---|---|---|
| Giải mã và phân loại lệnh | 2 dây tổ hợp | `StoreController.sv:220`, `:225` | F2 |
| Thanh ghi cấu hình | 12 thanh ghi, tổng 127 bit | `StoreController.sv:191-204` (rải rác) | F3 |
| Máy trạng thái điều khiển | 1 thanh ghi 2 bit | `StoreController.sv:190` | F4 |
| Bộ đếm quét | 6 thanh ghi | `StoreController.sv:194-195`, `:205-208` | F5 |
| Sinh địa chỉ và cờ điều khiển | Logic tổ hợp thuần | `StoreController.sv:514-527` | F5 |
| Đo hiệu năng và assertion | 4 dây + 3 assertion | `StoreController.sv:240-262`, `:529-532` | F7 |

---

## 2. Port Specification (IO Summary)

### 2.1 Thống kê tổng quát

| Hạng mục | Số lượng |
|---|---|
| Tổng số cổng | **116** |
| Cổng vào | 56 (tổng **279 bit**) |
| Cổng ra | 60 (tổng **254 bit**) |
| Cổng thuộc bó `status` (truyền thẳng) | 37 vào + 37 ra (**105 bit** mỗi chiều) |
| Cổng **dead logic** | **9** cổng vào (**27 bit**) |

Trong bảng dưới, bó 37 cổng `status` được gộp thành **một dòng** cho mỗi chiều
(giống cách trình bày của tài liệu LoadController) để bảng dễ đọc; tên đầy đủ của
37 trường được liệt kê ngay trong ô mô tả.

### 2.2 Bảng đặc tả cổng

Cột *Description* mô tả **thuần chức năng**: cổng đó làm gì trong hệ thống. Bản đồ
bit chi tiết của `rs1`/`rs2`, biểu thức RTL và vị trí dòng mã được đặt riêng ở các
tài liệu F1–F7 và ở mục 2.3 để bảng này gọn và dễ tra.

Ký hiệu `[Nb]` là độ rộng bus tính theo bit.

| # | Name | Dir | Description |
|---|---|---|---|
| | **Clock & Reset** | | |
| 1 | `clock` | In | [1b] Miền clock đồng bộ duy nhất của khối; mọi thanh ghi lấy mẫu tại cạnh lên. |
| 2 | `reset` | In | [1b] Reset đồng bộ, tích cực mức cao. Đưa máy trạng thái về trạng thái rảnh, xoá toàn bộ thanh ghi cấu hình và bộ đếm quét. |
| | **Giao tiếp `io_cmd` — Decoupled, vào: tầng phát lệnh → StoreController** | | |
| 3 | `io_cmd_ready` | Out | [1b] Back-pressure đầu vào: bằng 1 khi hàng đợi lệnh còn chỗ; hạ xuống 0 khi hàng đợi đầy để chặn lệnh mới. |
| 4 | `io_cmd_valid` | In | [1b] Tầng phát lệnh khẳng định payload trên `io_cmd_bits_*` hợp lệ trong chu kỳ hiện tại. |
| 5 | `io_cmd_bits_cmd_inst_funct` | In | [7b] Mã chức năng chọn loại lệnh. Khối chỉ phân biệt hai mã: `0x00` = lệnh cấu hình, `0x17` = MVOUT có đích là scratchpad; mọi mã khác được xử lý như MVOUT thông thường. |
| 6 | `io_cmd_bits_cmd_inst_rs2` | In | [5b] Chỉ số thanh ghi nguồn `rs2` trong tệp thanh ghi CPU. **DEAD LOGIC** — không tham gia đường dữ liệu nào của khối. |
| 7 | `io_cmd_bits_cmd_inst_rs1` | In | [5b] Chỉ số thanh ghi nguồn `rs1`. **DEAD LOGIC**. |
| 8 | `io_cmd_bits_cmd_inst_xd` | In | [1b] Cờ báo lệnh có ghi kết quả về thanh ghi đích. **DEAD LOGIC**. |
| 9 | `io_cmd_bits_cmd_inst_xs1` | In | [1b] Cờ báo lệnh có đọc `rs1`. **DEAD LOGIC**. |
| 10 | `io_cmd_bits_cmd_inst_xs2` | In | [1b] Cờ báo lệnh có đọc `rs2`. **DEAD LOGIC**. |
| 11 | `io_cmd_bits_cmd_inst_rd` | In | [5b] Chỉ số thanh ghi đích. **DEAD LOGIC**. |
| 12 | `io_cmd_bits_cmd_inst_opcode` | In | [7b] Trường opcode của lệnh mở rộng. **DEAD LOGIC** — khối không giải mã. |
| 13 | `io_cmd_bits_cmd_rs1` | In | [64b] Toán hạng 1, đổi ý nghĩa theo loại lệnh. Lệnh cấu hình: gói tham số hình học pooling, mã hàm kích hoạt và phần cao của hệ số tỉ lệ. Lệnh MVOUT: địa chỉ nền vùng nhớ ngoài. |
| 14 | `io_cmd_bits_cmd_rs2` | In | [64b] Toán hạng 2, đổi ý nghĩa theo loại lệnh. Lệnh cấu hình: bước nhảy hàng và phần thấp của hệ số tỉ lệ. Lệnh MVOUT: kích thước khối (số hàng, số cột), địa chỉ nội bộ nền và các cờ chọn không gian địa chỉ nguồn. |
| 15 | `io_cmd_bits_cmd_status_*` | In | [105b — 37 cổng] Bó trạng thái đặc quyền của CPU. Khối không giải mã, chỉ **pass-through** nguyên khối sang `io_dma_req_bits_status_*` cho tầng dịch địa chỉ. |
| 16 | `io_cmd_bits_rob_id_bits` | In | [6b] Thẻ định danh lệnh trong ROB. Được chốt lúc cấp phát ô theo dõi và trả về nguyên vẹn khi lệnh hoàn tất. |
| 17 | `io_cmd_bits_from_matmul_fsm` | In | [1b] Cờ nguồn gốc lệnh — do vòng lặp nhân ma trận sinh ra. **DEAD LOGIC**. |
| 18 | `io_cmd_bits_from_conv_fsm` | In | [1b] Cờ nguồn gốc lệnh — do vòng lặp tích chập sinh ra. **DEAD LOGIC**. |
| | **Giao tiếp `io_dma_req` — Decoupled, ra: StoreController → khối DMA** | | |
| 19 | `io_dma_req_ready` | In | [1b] Back-pressure đầu ra: khối DMA khẳng định nhận thêm được một beat. Bằng 0 sẽ đóng băng toàn bộ bộ đếm quét và máy trạng thái. |
| 20 | `io_dma_req_valid` | Out | [1b] Khối khẳng định payload yêu cầu hợp lệ. Beat đầu tiên của mỗi lệnh được phát ngay tại trạng thái rảnh. |
| 21 | `io_dma_req_bits_vaddr` | Out | [40b] Địa chỉ đích trong vùng nhớ ngoài của beat hiện tại; công thức sinh địa chỉ phụ thuộc chế độ quét. |
| 22 | `io_dma_req_bits_laddr_is_acc_addr` | Out | [1b] Chọn không gian địa chỉ nguồn: scratchpad (0) hay accumulator (1). |
| 23 | `io_dma_req_bits_laddr_accumulate` | Out | [1b] Cờ cộng dồn: gộp vào giá trị sẵn có trong accumulator thay vì ghi đè. |
| 24 | `io_dma_req_bits_laddr_read_full_acc_row` | Out | [1b] Đọc nguyên một hàng accumulator ở độ rộng đầy đủ, không thu gọn bitwidth. |
| 25 | `io_dma_req_bits_laddr_garbage` | Out | [12b] Trường phụ của địa chỉ nội bộ, pass-through từ lệnh. Là trường duy nhất trong bó `laddr` **không** bị ép giá trị khi beat rơi vào vùng đệm. |
| 26 | `io_dma_req_bits_laddr_garbage_bit` | Out | [1b] Cờ đánh dấu địa chỉ nội bộ không hợp lệ. |
| 27 | `io_dma_req_bits_laddr_data` | Out | [13b] Chỉ số hàng nguồn trong bộ nhớ nội bộ. Khi beat rơi ra ngoài biên ảnh, cả bó `laddr` bị ép về mẫu toàn 1 để khối phía sau trả về 0 thay vì truy cập bộ nhớ thật. |
| 28 | `io_dma_req_bits_dest` | Out | [1b] Chọn đích của dữ liệu là scratchpad. |
| 29 | `io_dma_req_bits_acc_act` | Out | [3b] Mã hàm kích hoạt áp trên đường đọc accumulator. Chỉ 2 bit thấp mang giá trị, bit cao **tie-off 0**. |
| 30 | `io_dma_req_bits_acc_scale` | Out | [36b] Hệ số nhân tỉ lệ áp trên đường đọc accumulator, phục vụ lượng tử hoá dữ liệu đầu ra. |
| 31 | `io_dma_req_bits_len` | Out | [16b] Số phần tử của beat hiện tại. Dải hiệu dụng 1–32; 10 bit cao **tie-off 0**. |
| 32 | `io_dma_req_bits_block` | Out | [8b] Chỉ số mảnh 32 phần tử trong hàng, dùng khi một hàng rộng hơn bề rộng đường truyền. |
| 33 | `io_dma_req_bits_status_*` | Out | [105b — 37 cổng] Bó trạng thái đặc quyền, **pass-through** nguyên khối từ đầu vào, không qua phép biến đổi nào. |
| 34 | `io_dma_req_bits_pool_en` | Out | [1b] Cờ tích luỹ pooling: 0 = khởi tạo cửa sổ mới, 1 = gộp vào giá trị đang tích luỹ. |
| 35 | `io_dma_req_bits_store_en` | Out | [1b] Strobe ghi: 1 = beat này chốt kết quả và ghi thật ra bộ nhớ; 0 = chỉ gom dữ liệu. |
| | **Giao tiếp `io_dma_resp` — vào: khối DMA → StoreController** | | |
| 36 | `io_dma_resp_valid` | In | [1b] Strobe báo một beat đã hoàn tất tại đích. Kênh **chỉ có `valid`**: không có back-pressure và không mang dữ liệu, nên mỗi xung được tính đúng một lượt hoàn tất. |
| | **Giao tiếp `io_completed` — Decoupled, ra: StoreController → ROB** | | |
| 37 | `io_completed_ready` | In | [1b] ROB sẵn sàng nhận báo hoàn tất. Bằng 0 thì báo hiệu được giữ nguyên và ô theo dõi chưa được giải phóng. |
| 38 | `io_completed_valid` | Out | [1b] Toàn bộ lệnh đã hoàn tất — đã nhận đủ số beat trả về. Mỗi lệnh phát đúng một lần. |
| 39 | `io_completed_bits` | Out | [6b] Thẻ ROB của lệnh vừa hoàn tất, trả về đúng giá trị đã nhận lúc cấp phát. |
| | **Tín hiệu trạng thái và đo hiệu năng** | | |
| 40 | `io_busy` | Out | [1b] Cờ bận mức khối, phủ **cả** pha phát yêu cầu lẫn pha chờ dữ liệu trả về. |
| 41 | `io_counter_event_signal_11` | Out | [1b] Sự kiện: máy trạng thái đang kẹt ở beat đầu tiên của một lệnh. |
| 42 | `io_counter_event_signal_12` | Out | [1b] Sự kiện: máy trạng thái đang trong pha quét. |
| 43 | `io_counter_event_signal_13` | Out | [1b] Sự kiện: khối đang ở cấu hình pooling. |
| 44 | `io_counter_event_signal_14` | Out | [1b] Sự kiện: yêu cầu bị khối DMA chặn — `valid` không gặp `ready`. Chỉ số chính xác nhất để ước lượng tổng thời gian nghẽn. |

**Ghi chú về bốn tín hiệu đếm sự kiện:** đây là **mức logic thuần**, không phải bộ
đếm. Bản thân khối không chứa bộ đếm hiệu năng nào; tầng ngoài phải tự lấy mẫu và
cộng dồn. Tên gọi "counter event" dễ gây hiểu nhầm.

### 2.3 Danh sách cổng dead logic

Chín cổng vào dưới đây **được ghi vào ô nhớ của hàng đợi lệnh nhưng đầu ra tương
ứng của hàng đợi bị bỏ trống** ở phía StoreController. Chúng chiếm chỗ trong ô
nhớ 274 bit nhưng **không ảnh hưởng tới bất kỳ cổng ra nào** của khối.

| # trong bảng | Cổng | Độ rộng | Bằng chứng — đầu ra hàng đợi bị bỏ trống |
|---|---|---|---|
| 6 | `io_cmd_bits_cmd_inst_rs2` | 5 bit | `StoreController.sv:449` — `.io_deq_bits_cmd_inst_rs2 (/* unused */)` |
| 7 | `io_cmd_bits_cmd_inst_rs1` | 5 bit | `StoreController.sv:450` |
| 8 | `io_cmd_bits_cmd_inst_xd` | 1 bit | `StoreController.sv:451` |
| 9 | `io_cmd_bits_cmd_inst_xs1` | 1 bit | `StoreController.sv:452` |
| 10 | `io_cmd_bits_cmd_inst_xs2` | 1 bit | `StoreController.sv:453` |
| 11 | `io_cmd_bits_cmd_inst_rd` | 5 bit | `StoreController.sv:454` |
| 12 | `io_cmd_bits_cmd_inst_opcode` | 7 bit | `StoreController.sv:455` |
| 17 | `io_cmd_bits_from_matmul_fsm` | 1 bit | `StoreController.sv:497` |
| 18 | `io_cmd_bits_from_conv_fsm` | 1 bit | `StoreController.sv:498` |
| | **Tổng** | **27 bit** | |

Đường đi của chúng: cổng vào → nối vào cổng nạp của hàng đợi
(`StoreController.sv:396-402`, `:444-445`) → ghép vào từ 274 bit ghi xuống ô nhớ
(`Queue2_GemminiCmd.sv:222`) → tách trở lại khi đọc ra
(`Queue2_GemminiCmd.sv:227-233`, `:275-276`) → **dừng lại ở đó**, vì phía
StoreController để trống.

**Ngoài chín cổng trên, còn ba dạng "chết một phần" cần lưu ý:**

| Đối tượng | Nội dung | Vị trí RTL |
|---|---|---|
| `io_dma_req_bits_len` | 10 bit cao là **hằng 0**; chỉ 6 bit thấp mang giá trị thật (dải 1–32) | `StoreController.sv:524` |
| `io_dma_req_bits_acc_act` | Bit cao là **hằng 0**; khối không thể chọn hàm kích hoạt có mã từ 4 trở lên | `StoreController.sv:311` |
| Bó `status_*` (105 bit mỗi chiều) | **Không chết**, nhưng chỉ **truyền thẳng** — không tham gia phép tính nào bên trong khối | `StoreController.sv:458-494` |

Cộng lại: trong tổng số **279 bit đầu vào**, có **27 bit hoàn toàn không dùng** và
**105 bit chỉ truyền thẳng** — tức khoảng **47 % số bit đầu vào không tham gia bất
kỳ phép tính nào** bên trong StoreController.

### 2.4 Một cổng đáng lẽ phải có nhưng không có

Hàng đợi lệnh có trường `rob_id_valid` (bit 265 của từ 274 bit), nhưng
StoreController **không có cổng vào tương ứng**. Trường này được **nối cứng lên
`1'h1`** ngay tại chỗ nạp (`StoreController.sv:442`).

Hệ quả: **mọi lệnh đi vào StoreController đều mặc nhiên được coi là có định danh
ROB hợp lệ**. Không có cách nào để tầng trên báo rằng một lệnh không cần theo dõi
hoàn thành.

---

## 3. Đối chiếu RTL — bảng kiểm tra

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | Khối có đúng 116 cổng: 56 vào, 60 ra | Đếm toàn bộ khai báo cổng `StoreController.sv:65-180` | ĐÚNG |
| 2 | Tổng độ rộng: 279 bit vào, 254 bit ra | Cộng độ rộng khai báo của từng cổng | ĐÚNG |
| 3 | Bó `status` có 37 cổng mỗi chiều, 105 bit | `StoreController.sv:79-115` (vào), `:133-169` (ra) | ĐÚNG |
| 4 | Reset là **đồng bộ**, tích cực mức cao | `StoreController.sv:274-275` — `always @(posedge clock) if (reset)` | ĐÚNG |
| 5 | Có đúng 2 instance sub-module trực tiếp | `StoreController.sv:390`, `:500` | ĐÚNG |
| 6 | `Queue2_GemminiCmd` chứa `ram_2x274` | `Queue2_GemminiCmd.sv:214` | ĐÚNG |
| 7 | Hàng đợi có 2 ô × 274 bit | `ram_2x274.sv:14` — `reg [273:0] Memory[0:1]` | ĐÚNG |
| 8 | `DMACommandTracker_1` chỉ có 1 ô theo dõi | `DMACommandTracker_1.sv:78-80` | ĐÚNG |
| 9 | `ram_2x274` bị loại khỏi coverage | `ram_2x274.sv:2` | ĐÚNG |
| 10 | `io_dma_resp` chỉ có `valid`, không có `ready` và không có trường dữ liệu | `StoreController.sv:172` — chỉ một cổng duy nhất mang tiền tố `io_dma_resp` | ĐÚNG |
| 11 | 9 cổng vào là dead logic, tổng 27 bit | `StoreController.sv:449-455`, `:497-498` | ĐÚNG |
| 12 | `funct` chỉ được so sánh với `0x00` và `0x17` | `StoreController.sv:220`, `:225` — không còn phép so sánh `funct` nào khác | ĐÚNG |
| 13 | `io_dma_req_bits_len` có 10 bit cao là hằng 0 | `StoreController.sv:524` | ĐÚNG |
| 14 | `io_dma_req_bits_acc_act` có bit cao là hằng 0 | `StoreController.sv:311` | ĐÚNG |
| 15 | `io_dma_req_bits_laddr_garbage` không bị ép khi vượt biên | `StoreController.sv:518` — không chứa `_GEN_9` | ĐÚNG |
| 16 | Không có cổng `io_cmd_bits_rob_id_valid`; trường này nối cứng `1'h1` | `StoreController.sv:442` | ĐÚNG |
| 17 | Bó `status` truyền thẳng ra `io_dma_req_bits_status_*` | `StoreController.sv:458-494` | ĐÚNG |
| 18 | `io_busy` là phép hoặc của hai điều kiện | `StoreController.sv:528` | ĐÚNG |
| 19 | Bốn tín hiệu đếm sự kiện là mức logic, không phải bộ đếm | `StoreController.sv:529-532` — đều là `assign` từ biểu thức tổ hợp | ĐÚNG |
| 20 | `io_cmd_ready` bằng `~full` của hàng đợi | `StoreController.sv:393` + `Queue2_GemminiCmd.sv:224` | ĐÚNG |
| 21 | Nguồn dữ liệu chọn bằng `rs2[31]` → `io_dma_req_bits_laddr_is_acc_addr` | `StoreController.sv:515` | ĐÚNG |
| 22 | `accumulate` ← `rs2[30]`, `read_full_acc_row` ← `rs2[29]` | `StoreController.sv:516`, `:232` | ĐÚNG |
| 23 | `is_acc_addr` còn bị đẩy lên 1 bởi `_GEN_9` (pooling vượt biên), không chỉ bởi `rs2[31]` | `StoreController.sv:231`, `:515` | ĐÚNG |
| 24 | Số hàng `rs2[53:48]` rộng 6 bit (tối đa 63); số cột `rs2[38:32]` rộng 7 bit (tối đa 127) | `StoreController.sv:269`, `:221` | ĐÚNG |
| 25 | Có 51 cổng `io_dma_req_bits_*`, tổng 240 bit | Cộng độ rộng khai báo `StoreController.sv:121-171` | ĐÚNG |
| 26 | Nhóm địa chỉ 7 cổng/69 bit; điều khiển 5 cổng/27 bit; hậu xử lý 2 cổng/39 bit; truyền thẳng 37 cổng/105 bit | Như trên | ĐÚNG |
| 27 | Không có cổng nào mang dữ liệu ma trận | Rà toàn bộ 116 tên cổng `StoreController.sv:65-180` — không có cổng `data`/`payload` mang giá trị phần tử | ĐÚNG |

**Kết luận kiểm tra:** 27/27 khẳng định khớp với RTL. Bảng đặc tả cổng ở mục 2.2
bao phủ trọn vẹn **116/116 cổng** của khối (44 dòng, trong đó 2 dòng gộp bó
`status` 37 cổng mỗi chiều).

### 3.1 Kiểm chứng bằng mô phỏng

| Hạng mục | Nội dung |
|---|---|
| Công cụ | Verilator 5.022 |
| File biên dịch | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |

**a) Lệnh cỡ lớn nhất mà trường bit cho phép** — `rows = 63`, `cols = 127`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Số mảnh `⌈127/32⌉` | 4 | 4 | **PASS** |
| Tổng số beat = `số_hàng × số_mảnh` | 252 | 252 | **PASS** |
| Tổng số phần tử chuyển đi (cộng dồn `io_dma_req_bits_len`) = `số_hàng × số_cột` | 8001 | 8001 | **PASS** |
| Bộ đếm ngược của ô theo dõi | 252 | 252 | **PASS** |

**b) `rs2[31]` chọn nguồn dữ liệu**:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| `rs2[31] = 0` → `is_acc_addr = 0` ở **mọi** beat | 4/4 beat | 4/4 beat | **PASS** |
| `rs2[31] = 0` → không beat nào có `is_acc_addr = 1` | 0 | 0 | **PASS** |
| `rs2[31] = 1` → `is_acc_addr = 1` ở **mọi** beat | 4/4 beat | 4/4 beat | **PASS** |
| `rs2[31] = 1` → không beat nào có `is_acc_addr = 0` | 0 | 0 | **PASS** |

**c) Ngoại lệ: `is_acc_addr` bị ép lên 1 khi pooling vượt biên** — lệnh có
`rs2[31] = 0`, chạy pooling với `upad = lpad = 1`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Số beat có `is_acc_addr = 1` dù `rs2[31] = 0` (địa chỉ rác) | 7 | 7 | **PASS** |
| Số beat có `is_acc_addr = 0` (địa chỉ thật) | 9 | 9 | **PASS** |

Kết quả mục c xác nhận trực tiếp cảnh báo ở mục 1.1a: **không được suy ra "đọc từ
accumulator" chỉ từ việc `is_acc_addr = 1`** — phải xét thêm cả `laddr_data` có
bằng `0x1FFF` hay không.

Ba nhóm phép kiểm tra trên nằm trong testbench `doc/tb/tb6_overview.cpp`
(**10/10 PASS**).
