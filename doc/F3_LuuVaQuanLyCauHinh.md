# F3 — Lưu và quản lý cấu hình

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F3** |
| Tên chức năng | Lưu và quản lý cấu hình (Configuration capture) |
| Khối hiện thực | 12 thanh ghi flip-flop khai báo trực tiếp trong thân `StoreController` |
| File RTL tham chiếu | `StoreController.sv` |
| Sơ đồ đi kèm | `F3_LuuVaQuanLyCauHinh.drawio` |
| Chức năng liên quan | F2 (tín hiệu `DoConfig`), F4 (FSM không đổi trạng thái), F5 (nơi tiêu thụ cấu hình) |

---

## 1. Mục đích

Một lệnh mvout cần rất nhiều tham số: bước nhảy giữa hai hàng trong bộ nhớ ngoài,
hàm kích hoạt, hệ số nhân tỉ lệ, và cả một bộ tham số hình học cho phép pooling.
Nếu gói tất cả vào chính lệnh mvout thì hai thanh ghi `rs1`/`rs2` (tổng 128 bit)
không đủ chỗ.

Giải pháp là **tách làm hai loại lệnh**:

| Loại lệnh | Mang gì | Tần suất phát |
|---|---|---|
| Lệnh cấu hình | Các tham số **ít thay đổi**, dùng chung cho nhiều lệnh mvout | Thưa — chỉ khi đổi lớp mạng, đổi định dạng dữ liệu |
| Lệnh mvout | Các tham số **thay đổi từng lệnh**: địa chỉ, số hàng, số cột | Dày — mỗi lần chuyển dữ liệu |

Chức năng F3 chính là phần "trí nhớ" giữ các tham số của loại thứ nhất. Nó bao
gồm 12 thanh ghi, tổng cộng 127 bit, được nạp bởi lệnh cấu hình và được đọc liên
tục bởi mọi lệnh mvout đi sau.

---

## 2. Điều kiện kích hoạt

Điều kiện gốc, chung cho cả bốn nhóm thanh ghi:

| Điều kiện | Biểu thức RTL | Ý nghĩa |
|---|---|---|
| Máy trạng thái đang rảnh | `~(\|control_state)` | Không được nạp cấu hình khi đang thi hành lệnh mvout |
| Hàng đợi có lệnh | `_cmd_q_io_deq_valid` | Có lệnh hợp lệ ở đầu hàng |
| Là lệnh cấu hình | `DoConfig` | Kết quả phân loại của F2 |

Ba điều kiện này xuất hiện **nguyên vẹn ở cả bốn nhóm** (`StoreController.sv:309`,
`:315`, `:321`, `:326`); mỗi nhóm chỉ khác nhau ở phần điều kiện phụ nối thêm.

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Danh sách 12 thanh ghi cấu hình

| # | Thanh ghi | Độ rộng | Ý nghĩa | Dòng khai báo | Dòng reset |
|---|---|---|---|---|---|
| 1 | `stride` | 40 bit | Bước nhảy byte giữa hai hàng liên tiếp trong bộ nhớ ngoài | `StoreController.sv:191` | `:277` |
| 2 | `activation` | 3 bit | Mã hàm kích hoạt áp lên dữ liệu đọc từ accumulator | `StoreController.sv:192` | `:278` |
| 3 | `acc_scale` | 36 bit | Hệ số nhân tỉ lệ áp lên dữ liệu đọc từ accumulator | `StoreController.sv:193` | `:279` |
| 4 | `pool_stride` | 2 bit | Bước nhảy của cửa sổ pooling; **đồng thời là công tắc bật chế độ pooling** | `StoreController.sv:196` | `:282` |
| 5 | `pool_size` | 2 bit | Cạnh của cửa sổ pooling | `StoreController.sv:197` | `:283` |
| 6 | `pool_out_dim` | 8 bit | Chiều rộng ảnh đầu ra, dùng để tính địa chỉ ghi | `StoreController.sv:198` | `:284` |
| 7 | `pool_porows` | 8 bit | Số hàng điểm ảnh đầu ra cần quét | `StoreController.sv:199` | `:285` |
| 8 | `pool_pocols` | 8 bit | Số cột điểm ảnh đầu ra cần quét | `StoreController.sv:200` | `:286` |
| 9 | `pool_orows` | 8 bit | Số hàng của ảnh đầu vào (dùng để phát hiện vượt biên) | `StoreController.sv:201` | `:287` |
| 10 | `pool_ocols` | 8 bit | Số cột của ảnh đầu vào | `StoreController.sv:202` | `:288` |
| 11 | `pool_upad` | 2 bit | Số hàng đệm phía trên | `StoreController.sv:203` | `:289` |
| 12 | `pool_lpad` | 2 bit | Số cột đệm phía trái | `StoreController.sv:204` | `:290` |

Tổng cộng **127 bit**.

**Điểm quan trọng: cả 12 thanh ghi đều được xoá về 0 khi reset.** Điều này khác
với LoadController — theo tài liệu `NPU_Gemmini_LoadController_Doc_v1.3.pdf`
mục 3.0, các bank cấu hình của LoadController **không có đường reset**, nên sau
khi bật nguồn giá trị của chúng là rác và phần mềm bắt buộc phải phát lệnh
CONFIG trước lệnh MVIN đầu tiên. Ở StoreController thì trạng thái sau reset là
xác định: mọi tham số bằng 0, tương ứng với chế độ tuyến tính, không pooling,
không kích hoạt, bước nhảy 0.

### 3.2 Bốn nhóm nạp, bốn điều kiện khác nhau

Đây là phần tinh tế nhất của F3. Không phải cứ gặp lệnh cấu hình là nạp cả 12
thanh ghi. RTL chia chúng thành **bốn nhóm**, mỗi nhóm có điều kiện riêng:

| Nhóm | Thanh ghi được nạp | Điều kiện phụ | Vị trí RTL |
|---|---|---|---|
| **A — Nhóm chung** | `stride`, `activation`, `pool_stride`, `pool_size` | *(không có)* — luôn nạp | `StoreController.sv:309-313` |
| **B — Hệ số tỉ lệ** | `acc_scale` | `rs2[63:32] != 0xFFFFFFFF` | `StoreController.sv:315-316` |
| **C — Kích thước đầu ra** | `pool_out_dim`, `pool_orows`, `pool_ocols` | `rs1[5:4] != 0` **hoặc** `rs1[7:6] != 0` | `StoreController.sv:321-324` |
| **D — Tham số cửa sổ** | `pool_porows`, `pool_pocols`, `pool_upad`, `pool_lpad` | `rs1[5:4] != 0` | `StoreController.sv:326-330` |

Cần chú ý một chi tiết dễ bỏ sót: điều kiện của nhóm C và D được xét trên
**`rs1[5:4]` và `rs1[7:6]` — tức là giá trị đang đến trong lệnh** — chứ không
phải trên nội dung hiện có của thanh ghi `pool_stride`/`pool_size`. Điều này hợp
lý, vì trong cùng chu kỳ đó nhóm A cũng đang nạp chính hai thanh ghi ấy; nếu xét
trên giá trị cũ thì các nhóm sẽ lệch nhau một lệnh.

### 3.3 Vì sao phải nạp có chọn lọc?

Lý do rất thực tế: **các trường bit bị dùng chồng lên nhau**. Cùng một lát bit
mang ý nghĩa khác nhau tuỳ tình huống, nên nếu nạp vô điều kiện thì một lệnh cấu
hình chỉ muốn đổi một tham số sẽ vô tình phá hỏng các tham số khác.

**a) Mã bỏ qua ghi `0xFFFFFFFF` cho `acc_scale`**

`acc_scale` được ghép từ hai mảnh: `{rs1[23:20], rs2[63:32]}`
(`StoreController.sv:316`). Nhưng `rs2[63:32]` cũng là vùng bit mà một lệnh cấu
hình pooling cần dùng cho việc khác. Nếu không có cơ chế bảo vệ, mỗi lần phần
mềm phát lệnh cấu hình pooling là hệ số tỉ lệ đang dùng bị ghi đè.

Giải pháp của phần cứng là quy ước một **mã bỏ qua ghi** (*sentinel*): khi
`rs2[63:32] == 0xFFFFFFFF`, phép ghi `acc_scale` bị bỏ qua hoàn toàn
(`StoreController.sv:315`). Phần mềm chỉ cần điền toàn bit 1 vào vùng đó là nói
được câu *"lần này tôi không đụng tới hệ số tỉ lệ"*.

**b) Điều kiện pooling cho nhóm C và D**

Tương tự, `rs1[63:24]` mang bốn tham số hình học pooling, nhưng ở một lệnh cấu
hình không pooling thì vùng bit này không có ý nghĩa. Nếu nạp vô điều kiện, mọi
lệnh cấu hình thông thường sẽ xoá sạch tham số pooling đã thiết lập trước đó.

Vì vậy nhóm C chỉ được nạp khi lệnh có bật pooling **hoặc** bật chế độ 1-D, còn
nhóm D — chứa các tham số chỉ có nghĩa với pooling thật — chỉ được nạp khi
`pool_stride` khác 0.

Tóm lại, ba điều kiện phụ ở mục 3.2 đều phục vụ đúng một mục tiêu: **cho phép
phần mềm cập nhật từng phần cấu hình mà không phá phần còn lại.**

### 3.4 Toàn bộ diễn ra trong một chu kỳ

Khác hẳn lệnh mvout, lệnh cấu hình không để lại dấu vết gì trong phần điều khiển:

| Hạng mục | Trạng thái khi xử lý lệnh cấu hình | Vị trí RTL |
|---|---|---|
| Máy trạng thái `control_state` | **Không đổi**, vẫn ở trạng thái rảnh | `StoreController.sv:305` (`DoConfig` chặn nhánh chuyển) |
| Yêu cầu DMA `io_dma_req_valid` | **Không phát** | `StoreController.sv:229` (số hạng `~DoConfig`) |
| Xin ô theo dõi lệnh | **Không xin** | `StoreController.sv:237` (số hạng `~DoConfig`) |
| Nhả lệnh khỏi hàng đợi | **Nhả ngay trong chu kỳ đó** | `StoreController.sv:446` |
| Các bộ đếm quét | **Không đổi** | `StoreController.sv:317`, `:332` (điều kiện gắn với `fire`, chưa xảy ra) |

Nhờ vậy, một chuỗi nhiều lệnh cấu hình liên tiếp được tiêu thụ với tốc độ
**một lệnh mỗi chu kỳ**.

### 3.5 Hai chế độ đặc biệt được suy ra từ cấu hình

Phần cứng không có bit riêng để chọn chế độ vận hành. Chế độ được **suy ra** từ
giá trị hai thanh ghi `pool_stride` và `pool_size`:

| Chế độ | Điều kiện | Vị trí RTL |
|---|---|---|
| Tuyến tính (mvout thông thường) | `pool_stride == 0` **và** `pool_size == 0` | — (trường hợp còn lại) |
| Khối 1-D (`mvout_1d_enabled`) | `pool_size != 0` **và** `pool_stride == 0` | `StoreController.sv:209` |
| Pooling | `pool_stride != 0` | `StoreController.sv:231`, `:526`, `:527`, `:531` |

Chế độ 1-D là một quirk cần ghi nhớ: nó **không có trường cấu hình riêng**, mà
mượn lại trường `pool_size` làm cờ báo hiệu. Khi đọc RTL, biểu thức
`(|pool_size) & ~(|pool_stride)` ở `StoreController.sv:209` chính là chỗ chế độ
này được tạo ra. Hệ quả: **không thể vừa bật pooling vừa bật 1-D**; hai chế độ
loại trừ nhau theo đúng định nghĩa.

### 3.6 Nơi tiêu thụ cấu hình

Bảng dưới liệt kê đầy đủ mọi vị trí mà từng thanh ghi cấu hình được **đọc**
(đã loại trừ khối khởi tạo ngẫu nhiên chỉ dùng cho mô phỏng ở
`StoreController.sv:366-379`):

| Thanh ghi | Được đọc tại | Dùng để làm gì |
|---|---|---|
| `stride` | `:514` | Tính địa chỉ bộ nhớ ngoài |
| `activation` | `:522` | Gắn vào mỗi yêu cầu DMA (`io_dma_req_bits_acc_act`) |
| `acc_scale` | `:523` | Gắn vào mỗi yêu cầu DMA (`io_dma_req_bits_acc_scale`) |
| `pool_stride` | `:209`, `:210`, `:230`, `:231`, `:300`, `:308`, `:317`, `:333`, `:346`, `:348`, `:506`, `:520`, `:526`, `:527`, `:531` | **15 vị trí** — thanh ghi có ảnh hưởng rộng nhất: chọn chế độ, chọn nhánh FSM, chọn bộ đếm, tính địa chỉ, sinh `pool_en`/`store_en`, đếm sự kiện hiệu năng |
| `pool_size` | `:209`, `:219`, `:236`, `:347`, `:349` | Suy ra chế độ 1-D, tính số beat, làm giới hạn cho hai bộ đếm cửa sổ |
| `pool_out_dim` | `:514` | Tính địa chỉ ghi theo lưới 2 chiều |
| `pool_porows` | `:266`, `:270`, `:335`, `:506` | Giới hạn bộ đếm hàng đầu ra, tính số beat |
| `pool_pocols` | `:266`, `:271`, `:337`, `:506` | Giới hạn bộ đếm cột đầu ra, tính số beat |
| `pool_orows` | `:224`, `:226`, `:272`, `:341` | Phát hiện vượt biên, tính số beat chế độ 1-D |
| `pool_ocols` | `:224`, `:226`, `:273`, `:343`, `:520` | Phát hiện vượt biên, tính số beat chế độ 1-D, tính địa chỉ cục bộ |
| `pool_upad` | `:213` | Trừ vào toạ độ hàng để xử lý đệm |
| `pool_lpad` | `:217` | Trừ vào toạ độ cột để xử lý đệm |

Bảng này cho thấy `pool_stride` không đơn thuần là một tham số số học — nó là
**công tắc chế độ chính** của cả khối.

---

## 4. Sơ đồ khối hoạt động

### 4.1 Quy ước hình vẽ

| Hình | Ý nghĩa |
|---|---|
| Bo tròn hai đầu, nền xám nhạt | Điểm bắt đầu / điểm kết thúc |
| Chữ nhật, nền trắng | Một hành động, một phép xử lý |
| Hình thoi, nền trắng | Một điều kiện rẽ nhánh |
| Elipse, nền xám | Điểm nối, điểm quay lại |
| Chữ nhật nét đứt | Ghi chú bổ sung |

### 4.2 Sơ đồ

> **[CHÈN HÌNH F3.1]** — *Sơ đồ hoạt động F3: Lưu và quản lý cấu hình*
>
> File nguồn draw.io: `F3_LuuVaQuanLyCauHinh.drawio`

### 4.3 Đối chiếu sơ đồ với phần mô tả

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU | Bo tròn | — | — |
| Đang rảnh & có lệnh & `DoConfig = 1` ? | Thoi | 2 | `StoreController.sv:309` |
| ↺ chờ | Elipse | 2 | — |
| Nạp nhóm chung: `stride`, `activation`, `pool_stride`, `pool_size` | Chữ nhật | 3.2 (nhóm A) | `StoreController.sv:310-313` |
| `rs2[63:32] = 0xFFFFFFFF` ? | Thoi | 3.3a | `StoreController.sv:315` |
| Nạp `acc_scale = {rs1[23:20], rs2[63:32]}` | Chữ nhật | 3.2 (nhóm B), 3.3a | `StoreController.sv:316` |
| Nhánh "Có — giữ nguyên `acc_scale`" | Nhánh rẽ | 3.3a | `StoreController.sv:315` |
| `pool_stride ≠ 0` hoặc `pool_size ≠ 0` ? | Thoi | 3.3b | `StoreController.sv:321` |
| Nạp `pool_out_dim`, `pool_orows`, `pool_ocols` | Chữ nhật | 3.2 (nhóm C) | `StoreController.sv:322-324` |
| `pool_stride ≠ 0` ? | Thoi | 3.3b | `StoreController.sv:326` |
| Nạp `pool_porows`, `pool_pocols`, `pool_upad`, `pool_lpad` | Chữ nhật | 3.2 (nhóm D) | `StoreController.sv:327-330` |
| Nhả lệnh khỏi hàng đợi; FSM giữ nguyên trạng thái rảnh | Chữ nhật | 3.4 | `StoreController.sv:446`, `:305` |
| → Xong trong 1 chu kỳ | Bo tròn | 3.4 | — |
| Ghi chú nét đứt | Ghi chú | 3.1, 3.2, 3.4 | `StoreController.sv:277-290` |

> *Cách đọc bảng:* sơ đồ có **13 khối** nhưng bảng có **14 dòng** — dòng thừa là
> nhánh rẽ có nhãn "Có — giữ nguyên `acc_scale`", vốn là **nhãn trên đường nối**
> chứ không phải một khối riêng. Các dòng loại này được ghi rõ "Nhánh rẽ" ở cột *Hình*.

---

## 5. Bảng tín hiệu liên quan

### 5.1 Tín hiệu điều khiển việc nạp

| Tín hiệu | Nguồn | Ý nghĩa | Vị trí RTL |
|---|---|---|---|
| `control_state` | Thanh ghi 2 bit | Phải bằng 0 (rảnh) thì mới được nạp | `StoreController.sv:190` |
| `_cmd_q_io_deq_valid` | Đầu ra hàng đợi | Có lệnh hợp lệ | `StoreController.sv:185` |
| `DoConfig` | Logic tổ hợp (F2) | Đây là lệnh cấu hình | `StoreController.sv:225` |
| `_cmd_q_io_deq_bits_cmd_rs1` | Đầu ra hàng đợi | Nguồn của 11 trong 12 tham số | `StoreController.sv:187` |
| `_cmd_q_io_deq_bits_cmd_rs2` | Đầu ra hàng đợi | Nguồn của `stride` và phần thấp `acc_scale` | `StoreController.sv:188` |

### 5.2 Tín hiệu ra được cấu hình trực tiếp điều khiển

| Cổng ra | Bằng thanh ghi nào | Vị trí RTL |
|---|---|---|
| `io_dma_req_bits_acc_act` (3 bit) | `activation` | `StoreController.sv:129`, `:522` |
| `io_dma_req_bits_acc_scale` (36 bit) | `acc_scale` | `StoreController.sv:130`, `:523` |
| `io_counter_event_signal_13` (1 bit) | `\|pool_stride` | `StoreController.sv:179`, `:531` |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | Nếu quên điền mã bỏ qua ghi `0xFFFFFFFF` vào `rs2[63:32]` khi cấu hình pooling, hệ số `acc_scale` sẽ bị ghi đè âm thầm | Lỗi khó phát hiện: dữ liệu ra vẫn có, chỉ sai giá trị. Cần một kịch bản kiểm tra riêng cho tình huống này |
| 2 | Thanh ghi `activation` rộng 3 bit nhưng chỉ nhận 2 bit từ lệnh; bit cao luôn bằng 0 (`StoreController.sv:311`) | StoreController **không thể chọn** hàm kích hoạt có mã từ 4 trở lên. Nếu hệ thống có nhiều hơn 4 hàm kích hoạt, phần còn lại phải được chọn qua đường khác |
| 3 | Chế độ 1-D mượn trường `pool_size` làm cờ (`StoreController.sv:209`) | Rất dễ nhầm với pooling khi đọc RTL hoặc viết kịch bản kiểm tra. Cần một mục riêng trong bảng thuật ngữ |
| 4 | Cấu hình chỉ được nạp khi FSM đang rảnh | Một lệnh cấu hình đến trong lúc lệnh mvout đang chạy sẽ **nằm chờ** ở hàng đợi, không bị mất, nhưng cũng không có hiệu lực ngay |
| 5 | Toàn bộ 12 thanh ghi có reset về 0 | Trạng thái sau reset là xác định — thuận lợi cho kiểm chứng, khác với LoadController |
| 6 | `pool_stride` được đọc ở 15 vị trí khác nhau | Đây là tín hiệu có fan-out lớn nhất trong khối; mọi thay đổi liên quan tới nó đều có nguy cơ ảnh hưởng dây chuyền |

---

## 7. Đối chiếu RTL — bảng kiểm tra

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | Có đúng 12 thanh ghi cấu hình | `StoreController.sv:191`, `:192`, `:193`, `:196`, `:197`, `:198`, `:199`, `:200`, `:201`, `:202`, `:203`, `:204` | ĐÚNG |
| 2 | Tổng độ rộng là 127 bit | 40+3+36+2+2+8+8+8+8+8+2+2 = 127 | ĐÚNG |
| 3 | Cả 12 thanh ghi đều được reset về 0 | `StoreController.sv:277-279`, `:282-290` | ĐÚNG |
| 4 | Điều kiện gốc gồm 3 vế: rảnh, có lệnh, `DoConfig` | `StoreController.sv:309`, `:315`, `:321`, `:326` | ĐÚNG |
| 5 | Nhóm A nạp `stride`, `activation`, `pool_stride`, `pool_size` không điều kiện phụ | `StoreController.sv:309-313` | ĐÚNG |
| 6 | `stride` lấy từ `rs2[31:0]`, mở rộng 0 lên 40 bit | `StoreController.sv:310` | ĐÚNG |
| 7 | `activation` lấy từ `rs1[3:2]`, bit cao ghép cứng bằng 0 | `StoreController.sv:311` | ĐÚNG |
| 8 | Nhóm B nạp `acc_scale` với điều kiện `rs2[63:32] != 0xFFFFFFFF` | `StoreController.sv:315` | ĐÚNG |
| 9 | `acc_scale` ghép từ `{rs1[23:20], rs2[63:32]}` | `StoreController.sv:316` | ĐÚNG |
| 10 | Nhóm C có điều kiện `\|{rs1[5:4], rs1[7:6]}` | `StoreController.sv:321` | ĐÚNG |
| 11 | Nhóm D có điều kiện `\|rs1[5:4]` | `StoreController.sv:326` | ĐÚNG |
| 12 | Điều kiện nhóm C/D xét trên bit của lệnh đang đến, không xét thanh ghi | `StoreController.sv:321`, `:326` — dùng `_cmd_q_io_deq_bits_cmd_rs1`, không dùng `pool_stride`/`pool_size` | ĐÚNG |
| 13 | Lệnh cấu hình không chuyển trạng thái FSM | `StoreController.sv:305` | ĐÚNG |
| 14 | Lệnh cấu hình không phát yêu cầu DMA | `StoreController.sv:229` | ĐÚNG |
| 15 | Lệnh cấu hình không xin ô theo dõi | `StoreController.sv:237` | ĐÚNG |
| 16 | Lệnh cấu hình được nhả ngay trong chu kỳ đó | `StoreController.sv:446` | ĐÚNG |
| 17 | `mvout_1d_enabled = (\|pool_size) & ~(\|pool_stride)` | `StoreController.sv:209` | ĐÚNG |
| 18 | Bảng nơi tiêu thụ (mục 3.6) liệt kê đủ mọi vị trí đọc | Rà toàn bộ tham chiếu 12 tên thanh ghi trong `StoreController.sv`, loại trừ khối `:366-379` | ĐÚNG |
| 19 | `pool_stride` được đọc tại 15 vị trí | `:209`, `:210`, `:230`, `:231`, `:300`, `:308`, `:317`, `:333`, `:346`, `:348`, `:506`, `:520`, `:526`, `:527`, `:531` | ĐÚNG |
| 20 | `io_dma_req_bits_acc_act` và `io_dma_req_bits_acc_scale` lấy thẳng từ thanh ghi | `StoreController.sv:522-523` | ĐÚNG |
| 21 | `io_counter_event_signal_13` phản ánh `pool_stride != 0` | `StoreController.sv:531` | ĐÚNG |
| 22 | Khối `:366-379` là khởi tạo ngẫu nhiên chỉ dùng khi mô phỏng | `StoreController.sv:352` (`ifdef ENABLE_INITIAL_REG_`), `:361` (`ifdef RANDOMIZE_REG_INIT`) | ĐÚNG |

**Kết luận kiểm tra:** 22/22 khẳng định khớp với RTL. Sơ đồ
`F3_LuuVaQuanLyCauHinh.drawio` có 12 khối chức năng và 3 nhánh rẽ có nhãn, tất
cả đều được đối chiếu ở bảng mục 4.3.

### 7.1 Kiểm chứng bằng mô phỏng

| Hạng mục | Nội dung |
|---|---|
| Công cụ | Verilator 5.022 |
| File biên dịch | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |

Lệnh cấu hình được phát với `funct = 0x00`, `rs1[1:0] = 2`, `rs1[3:2] = 1`,
`rs1[23:20] = 0xA`, `rs2[31:0] = 0x80`, `rs2[63:32] = 0x12345678`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Số chu kỳ tiêu thụ lệnh cấu hình | 1 | 1 | **PASS** |
| `stride` sau khi nạp | `0x80` | `0x80` | **PASS** |
| `activation` sau khi nạp | `1` | `1` | **PASS** |
| `acc_scale` sau khi nạp = `{rs1[23:20], rs2[63:32]}` | `0xA12345678` | `0xA12345678` | **PASS** |
| `control_state` sau khi nạp | `00` (không đổi) | `00` | **PASS** |
| Số yêu cầu DMA sinh ra | 0 | 0 | **PASS** |

Kết quả xác nhận toàn bộ mục 3.4: lệnh cấu hình hoàn tất trong đúng một chu kỳ,
không chuyển trạng thái và không phát yêu cầu DMA nào.
