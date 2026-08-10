# F1 — Tiếp nhận và đệm lệnh (`cmd_q`)

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F1** |
| Tên chức năng | Tiếp nhận và đệm lệnh (Command intake & buffering) |
| Khối hiện thực | `Queue2_GemminiCmd cmd_q` + sub-module `ram_2x274 ram_ext` |
| File RTL tham chiếu | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `ram_2x274.sv` |
| Sơ đồ đi kèm | `F1_TiepNhanVaDemLenh.drawio` |
| Chức năng liên quan | F2 (giải mã), F3 (cấu hình), F4 (FSM), F6 (`io_busy`) |

> **"Hàng đợi" trong tài liệu này = instance `cmd_q` (`Queue2_GemminiCmd`) —
> xem định nghĩa đầy đủ ở mục 0.

---

## 0. Định nghĩa: "hàng đợi" trong tài liệu này là gì?

Từ mục 1 trở đi, cụm từ **"hàng đợi"** được dùng liên tục như một danh từ đã biết.
Để tránh hiểu nhầm, định nghĩa chính xác như sau:

> **"Hàng đợi" = instance `cmd_q`, tức module `Queue2_GemminiCmd`**
> (khởi tạo tại `StoreController.sv:390`).

Đây **không phải chỉ là ô nhớ**. "Hàng đợi" là tên gọi chung cho **cả một khối
lắp ráp gồm hai phần**:

| Thành phần | Là gì | Vai trò |
|---|---|---|
| **Bộ nhớ** — `ram_ext` (instance của `ram_2x274`) | 2 dòng × 274 bit, nằm **bên trong** `cmd_q` (`Queue2_GemminiCmd.sv:214`) | Nơi thực sự lưu nội dung lệnh |
| **Logic điều khiển** — nằm trực tiếp trong `Queue2_GemminiCmd` | 3 thanh ghi 1 bit (`wrap`, `wrap_1`, `maybe_full`) + vài dây tổ hợp | Quyết định ghi vào ô nào, đọc từ ô nào, còn chỗ hay không |

Nói cách khác:

```
"Hàng đợi" (cmd_q)
├── Logic điều khiển: wrap, wrap_1, maybe_full, ptr_match, empty, full, do_enq, do_deq
└── ram_ext: 2 × 274 bit — nơi chứa dữ liệu lệnh
```

Khi tài liệu viết *"hàng đợi còn chỗ"*, *"đầu hàng đợi"*, *"nhả lệnh khỏi hàng
đợi"* — tất cả đều nói về **cùng một khối lắp ráp** này, chỉ khác nhau ở việc
đang nhắc tới phần điều khiển hay phần bộ nhớ của nó. Ba cách gọi sau đây đồng
nghĩa và được dùng thay nhau tự do trong tài liệu:

| Cách gọi | Xuất hiện ở |
|---|---|
| "hàng đợi" | Phần lớn tài liệu — cách gọi ngắn, mặc định |
| "hàng đợi lệnh" | Khi muốn nhấn mạnh nó chứa *lệnh* (không phải dữ liệu ma trận) |
| `cmd_q` | Khi cần chỉ đích danh tên instance trong RTL |

**Lưu ý phân biệt với các khối khác cùng nhắc tới trong tài liệu:**

| Khối | Có phải "hàng đợi" không ? | Vì sao |
|---|---|---|
| `cmd_q` (`Queue2_GemminiCmd`) | **Đúng** | Đây chính là định nghĩa ở trên |
| `ram_ext` (`ram_2x274`) | Chỉ là **một phần** của hàng đợi | Là ô nhớ bên trong `cmd_q`, không tồn tại độc lập ngoài F1 |
| `cmd_tracker` (`DMACommandTracker_1`) | **Không** | Đây là "ô theo dõi" của F6 — dùng để đếm phản hồi DMA, hoàn toàn khác chức năng với hàng đợi lệnh |

---

## 1. Mục đích

StoreController nhận lệnh từ tầng phát lệnh của bộ xử lý, nhưng **tốc độ nhận
lệnh và tốc độ thi hành lệnh không giống nhau**. Một lệnh mvout có thể mất hàng
trăm chu kỳ để thi hành, trong khi tầng trên có thể đẩy lệnh xuống liên tiếp
từng chu kỳ một. Nếu nối thẳng hai bên với nhau thì tầng trên sẽ phải đứng chờ
suốt, hoặc tệ hơn là lệnh bị mất.

Chức năng F1 giải quyết vấn đề đó bằng một **hàng đợi lệnh** đặt ngay ở cửa vào
của khối. Hàng đợi này làm ba việc:

| # | Nhiệm vụ | Ý nghĩa thực tế |
|---|---|---|
| 1 | **Chứa tạm lệnh** | Tầng trên gửi lệnh xong là xong việc, không phải chờ khối thi hành xong |
| 2 | **Giữ lệnh đang thi hành** | Toàn bộ tham số của lệnh (`rs1`, `rs2`) được giữ nguyên vẹn tại đầu hàng đợi trong suốt thời gian thi hành, đóng vai trò như một thanh ghi lệnh |
| 3 | **Báo bận khi đầy** | Khi không còn chỗ, hàng đợi tự hạ tín hiệu sẵn sàng để chặn lệnh mới, tránh ghi đè |

Nhiệm vụ số 2 là điểm đặc biệt nhất và sẽ được giải thích kỹ ở mục 3.5.

---

## 2. Điều kiện kích hoạt

| Sự kiện | Điều kiện RTL | Kết quả |
|---|---|---|
| **Nạp lệnh vào hàng** (enqueue) | `~full & io_enq_valid` — hàng đợi còn chỗ và bên ngoài đang trình lệnh hợp lệ | Ghi 274 bit lệnh vào ô nhớ, đảo con trỏ ghi |
| **Nhả lệnh khỏi hàng** (dequeue) | `io_deq_ready & ~empty` — khối điều khiển cho phép nhả và hàng đợi không rỗng | Đảo con trỏ đọc, lệnh kế tiếp trở thành lệnh đầu hàng |
| **Chặn lệnh mới** | `full == 1` | `io_cmd_ready` bị hạ xuống 0 |

Ba điều kiện trên hoàn toàn độc lập với máy trạng thái điều khiển ở F4; hàng đợi
là một mạch tự trị.

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Hình dung tổng quát

Có thể hình dung `cmd_q` như **một ống chứa được đúng hai lệnh**. Lệnh đi vào ở
một đầu, đi ra ở đầu kia, theo đúng thứ tự vào trước ra trước (FIFO). Điểm khác
với một ống thông thường: lệnh **không tự chảy ra**. Nó chỉ rời khỏi ống khi
khối điều khiển chủ động ra lệnh "nhả" — và thời điểm đó do F3/F4 quyết định.

Vì sao lại chọn đúng **hai** ô? Vì đó là con số tối thiểu để đạt được hai việc
cùng lúc: một ô giữ lệnh đang thi hành, và một ô chứa sẵn lệnh kế tiếp để không
lãng phí chu kỳ khi lệnh hiện tại vừa kết thúc.

### 3.2 Cấu tạo phần cứng

Hàng đợi được dựng từ hai phần rất nhỏ:

| Thành phần | Vai trò | Vị trí RTL |
|---|---|---|
| `ram_2x274` (`ram_ext`) | Ô nhớ 2 dòng × 274 bit — nơi chứa nội dung lệnh | `Queue2_GemminiCmd.sv:214-223`, `ram_2x274.sv:14` |
| `wrap` (1 bit) | **Con trỏ ghi** — trỏ vào ô sẽ nhận lệnh tiếp theo | `Queue2_GemminiCmd.sv:171` |
| `wrap_1` (1 bit) | **Con trỏ đọc** — trỏ vào ô đang chứa lệnh đầu hàng | `Queue2_GemminiCmd.sv:172` |
| `maybe_full` (1 bit) | Cờ phân biệt "rỗng" với "đầy" | `Queue2_GemminiCmd.sv:173` |

Cả ba thanh ghi trên đều được xoá về 0 khi reset (`Queue2_GemminiCmd.sv:180-184`).

**Vì sao cần cờ `maybe_full`?** Với hàng đợi 2 ô, con trỏ ghi và con trỏ đọc
đều chỉ rộng 1 bit. Khi hàng **rỗng** thì hai con trỏ trùng nhau; nhưng khi hàng
**đầy** (đã ghi 2 lệnh, con trỏ ghi quay vòng đúng một lượt) thì chúng cũng
trùng nhau. Chỉ nhìn hai con trỏ thì không phân biệt được hai tình huống trái
ngược này. Cờ `maybe_full` chính là bit thứ ba dùng để phá thế hoà đó:

| Trạng thái | Biểu thức RTL | Diễn giải |
|---|---|---|
| `ptr_match` | `wrap == wrap_1` | Hai con trỏ trùng nhau (`Queue2_GemminiCmd.sv:174`) |
| `empty` | `ptr_match & ~maybe_full` | Trùng nhau **và** thao tác cuối là "nhả" ⇒ rỗng (`:175`) |
| `full` | `ptr_match & maybe_full` | Trùng nhau **và** thao tác cuối là "nạp" ⇒ đầy (`:176`) |

Từ đó suy ra hai tín hiệu bắt tay ra bên ngoài:

- `io_enq_ready = ~full` (`Queue2_GemminiCmd.sv:224`) → nối thẳng ra cổng
  `io_cmd_ready` của StoreController (`StoreController.sv:393`).
- `io_deq_valid = ~empty` (`Queue2_GemminiCmd.sv:225`) → báo cho khối điều khiển
  biết "đang có lệnh chờ xử lý".

### 3.3 Nạp lệnh vào hàng đợi

Khi bên ngoài trình một lệnh (`io_cmd_valid = 1`) và hàng đợi còn chỗ, tín hiệu
nội bộ `do_enq` lên 1 (`Queue2_GemminiCmd.sv:177`). Tại cạnh lên đồng hồ kế tiếp,
hai việc xảy ra đồng thời:

1. Toàn bộ 274 bit của lệnh được ghi vào ô nhớ mà con trỏ ghi đang trỏ tới
   (`ram_2x274.sv:15-17`, cổng ghi được kích hoạt bởi `W0_en = do_enq`).
2. Con trỏ ghi được **đảo trạng thái** để lần sau ghi sang ô còn lại
   (`Queue2_GemminiCmd.sv:186-187`).

**"Đảo trạng thái" cụ thể là làm gì?** Biểu thức RTL thực hiện việc này là một
phép trừ:

```
wrap <= wrap - 1'h1        (Queue2_GemminiCmd.sv:187)
```

Nhưng `wrap` chỉ rộng **đúng 1 bit**, nên phép trừ này không mang ý nghĩa đếm số
học — nó chỉ có hai kết quả có thể xảy ra:

| `wrap` trước | Phép tính | `wrap` sau |
|---|---|---|
| `0` | `0 − 1` → mượn, tràn dưới, kết quả bị cắt còn 1 bit → `1` | `1` |
| `1` | `1 − 1` → `0` | `0` |

Nói cách khác: **`0` biến thành `1`, `1` biến thành `0`** — đây chính xác là
**phép đảo bit (NOT)**, chỉ được viết dưới dạng "trừ 1" vì đó là cách công cụ
sinh mã tự động (Chisel → SystemVerilog) biểu diễn một bộ đếm 1 bit. Với đúng 1
bit thì "trừ 1" và "cộng 1" cho ra cùng một kết quả, nên hành vi vẫn hoàn toàn
đúng (xem thêm mục 6, điểm 1).

**Vì sao "đảo bit" lại đồng nghĩa với "chuyển sang ô còn lại"?** Vì `wrap`
không phải một cờ trừu tượng — nó được nối **thẳng làm địa chỉ ghi** của ô nhớ:

```
W0_addr = wrap        (Queue2_GemminiCmd.sv:219)
```

Ô nhớ chỉ có đúng 2 dòng, đánh số `0` và `1` (`reg [273:0] Memory[0:1]`,
`ram_2x274.sv:14`). Vậy `wrap = 0` nghĩa là *"lần ghi tới sẽ rơi vào dòng 0"*,
còn `wrap = 1` nghĩa là *"rơi vào dòng 1"*. Đảo bit ⇒ đảo luôn dòng đích của
lần ghi kế tiếp:

| Vừa ghi lệnh vào | `wrap` **trước** khi đảo | `wrap` **sau** khi đảo | Lần ghi kế tiếp rơi vào |
|---|---|---|---|
| Dòng 0 | `0` | `1` | Dòng 1 (ô còn lại) |
| Dòng 1 | `1` | `0` | Dòng 0 (ô còn lại) |

Đó là toàn bộ cơ chế khiến hai ô được dùng luân phiên: **không có bộ giải mã địa
chỉ nào cả**, chỉ một bit lật qua lật lại và được dùng trực tiếp làm địa chỉ.

Có một trường được **cố định cứng ngay tại chỗ nối**, không lấy từ bên ngoài:
`io_enq_bits_rob_id_valid` luôn bằng `1'h1` (`StoreController.sv:442`). Nghĩa là
mọi lệnh đi vào StoreController đều được coi là có định danh ROB hợp lệ.

### 3.4 Đọc lệnh ở đầu hàng đợi — không tốn chu kỳ nào

Đây là một đặc điểm quan trọng khi phân tích thời gian (timing).

Cổng đọc của ô nhớ là **đọc tổ hợp**, không phải đọc đồng bộ: giá trị đầu ra
được gán trực tiếp theo địa chỉ, không đi qua thanh ghi trung gian nào
(`ram_2x274.sv:33`). Ngoài ra, tín hiệu cho phép đọc được nối cứng lên 1
(`R0_en = 1'h1`, `Queue2_GemminiCmd.sv:216`) nên cổng đọc luôn tích cực.

Hệ quả thực tế: **ngay trong chu kỳ mà một lệnh trở thành lệnh đầu hàng, mọi
trường của nó đã sẵn sàng cho khối giải mã** — `funct`, `rs1`, `rs2`, `rob_id`
đều dùng được ngay, không mất một chu kỳ chờ. Nhờ vậy khối điều khiển có thể
vừa giải mã vừa phát yêu cầu DMA đầu tiên trong cùng một chu kỳ (xem F4).

### 3.5 Nhả lệnh khỏi hàng đợi — điểm mấu chốt của F1

Trong một hàng đợi thông thường, lệnh vừa được đọc ra là lập tức bị nhả đi. Ở
StoreController thì **không**.

StoreController không sao chép lệnh sang một thanh ghi lệnh riêng. Mọi phép tính
địa chỉ trong suốt quá trình thi hành đều lấy `rs1`/`rs2` **trực tiếp từ đầu ra
hàng đợi**. Vì vậy lệnh **bắt buộc phải nằm yên tại đầu hàng đợi** cho đến khi
beat cuối cùng của nó được phát xong; nếu nhả sớm, các phép tính địa chỉ của
những beat còn lại sẽ lấy nhầm dữ liệu của lệnh kế tiếp.

Điều đó được thực hiện bằng cách khối điều khiển giữ `io_deq_ready = 0` gần như
suốt thời gian thi hành, chỉ nâng lên 1 tại đúng một chu kỳ. Biểu thức đầy đủ
nằm ở `StoreController.sv:446`, tóm tắt như sau:

| Tình huống | `io_deq_ready` | Giải thích |
|---|---|---|
| Đang rảnh, lệnh đầu hàng là lệnh **cấu hình** | **1** | Cấu hình xử lý xong trong 1 chu kỳ, nhả ngay (xem F3) |
| Đang rảnh, lệnh đầu hàng là lệnh **mvout** | 0 | Lệnh phải ở lại để phục vụ cả chuỗi beat |
| Đang chờ beat đầu tiên được chấp nhận | 0 | Chưa phát được beat nào |
| Đang quét, **chưa** tới beat cuối | 0 | Còn cần `rs1`/`rs2` |
| Đang quét, **đúng** beat cuối | **1** | Nhả lệnh, quay về trạng thái rảnh (xem F4) |

Nói gọn: **hàng đợi vừa là bộ đệm, vừa là thanh ghi lệnh đang thi hành.** Đây là
lựa chọn thiết kế tiết kiệm — không tốn thêm 274 flip-flop cho một thanh ghi
lệnh riêng — nhưng đổi lại làm cho điều kiện nhả lệnh trở nên phức tạp.

### 3.6 Nạp và nhả trong cùng một chu kỳ

Hai thao tác nạp và nhả hoàn toàn có thể xảy ra đồng thời. Cờ `maybe_full` chỉ
được cập nhật khi hai thao tác **khác nhau** (`Queue2_GemminiCmd.sv:190-191`):

| `do_enq` | `do_deq` | Cập nhật `maybe_full` | Số lệnh trong hàng |
|---|---|---|---|
| 0 | 0 | Giữ nguyên | Không đổi |
| 1 | 0 | ← 1 | Tăng 1 |
| 0 | 1 | ← 0 | Giảm 1 |
| 1 | 1 | **Giữ nguyên** | **Không đổi** |

Dòng cuối chính là trường hợp vừa nạp vừa nhả: hai con trỏ cùng đảo, khoảng cách
giữa chúng không đổi, nên số lệnh trong hàng cũng không đổi và cờ đầy/rỗng không
cần chỉnh sửa.

### 3.7 Bản đồ 274 bit của một lệnh

Nội dung một lệnh được ghép thành một từ 274 bit trước khi ghi vào ô nhớ
(`Queue2_GemminiCmd.sv:222`) và được tách trở lại khi đọc ra (`:226-276`):

| Bit | Trường | StoreController có dùng ? |
|---|---|---|
| `[6:0]` | `cmd_inst_funct` — mã chức năng lệnh | **Có** — dùng cho giải mã ở F2 (`StoreController.sv:448`) |
| `[31:7]` | `cmd_inst_*` còn lại (`rs2`, `rs1`, `xd`, `xs1`, `xs2`, `rd`, `opcode`) | Không (`StoreController.sv:449-455`) |
| `[95:32]` | `cmd_rs1` (64 bit) | **Có** — địa chỉ nền và tham số cấu hình (`Queue2_GemminiCmd.sv:234`) |
| `[159:96]` | `cmd_rs2` (64 bit) | **Có** — kích thước, địa chỉ cục bộ, cờ (`Queue2_GemminiCmd.sv:235`) |
| `[264:160]` | `cmd_status_*` — trạng thái đặc quyền CPU | **Có** — truyền thẳng sang `io_dma_req_bits_status_*` (`StoreController.sv:458-494`) |
| `[265]` | `rob_id_valid` | Không (`StoreController.sv:495`) |
| `[271:266]` | `rob_id_bits` (6 bit) | **Có** — định danh để báo hoàn thành ở F6 (`StoreController.sv:496`) |
| `[272]` | `from_matmul_fsm` | Không (`StoreController.sv:497`) |
| `[273]` | `from_conv_fsm` | Không (`StoreController.sv:498`) |

Nhóm `cmd_status_*` đáng chú ý: StoreController **không đọc, không diễn giải,
không sửa** nhóm này. Nó chỉ chuyển nguyên khối từ đầu ra hàng đợi sang yêu cầu
DMA, để tầng dịch địa chỉ phía sau biết lệnh đang chạy ở mức đặc quyền nào.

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

> **[CHÈN HÌNH F1.1]** — *Sơ đồ hoạt động F1: Tiếp nhận và đệm lệnh*
>
> File nguồn draw.io: `F1_TiepNhanVaDemLenh.drawio`

### 4.3 Đối chiếu sơ đồ với phần mô tả

Mỗi khối trên sơ đồ tương ứng với đúng một đoạn mô tả ở mục 3 và một vị trí RTL:

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU | Bo tròn | — | — |
| Lệnh mới trên `io_cmd` | Chữ nhật | 3.3 | `StoreController.sv:394` |
| Hàng đợi còn chỗ ? | Thoi | 3.2 | `Queue2_GemminiCmd.sv:176` (`full`) |
| Chặn nhận lệnh: `io_cmd_ready = 0` | Chữ nhật | 3.2 | `Queue2_GemminiCmd.sv:224` |
| ↺ chờ | Elipse | 3.2 | — |
| Ghi lệnh vào ô trống, đảo con trỏ ghi | Chữ nhật | 3.3 | `Queue2_GemminiCmd.sv:186-187`, `ram_2x274.sv:15-17` |
| Đầu hàng đợi khả dụng ngay (đọc tổ hợp, 0 chu kỳ) | Hình bình hành | 3.4 | `ram_2x274.sv:33`, `Queue2_GemminiCmd.sv:216` |
| Cho phép nhả lệnh ? | Thoi | 3.5 | `StoreController.sv:446` |
| Giữ nguyên lệnh ở đầu hàng | Chữ nhật | 3.5 | `Queue2_GemminiCmd.sv:178` (`do_deq = 0`) |
| ↺ giữ | Elipse | 3.5 | — |
| Đảo con trỏ đọc → nhả lệnh | Chữ nhật | 3.5 | `Queue2_GemminiCmd.sv:188-189` |
| → Lệnh kế tiếp | Bo tròn | 3.1 | — |
| Ghi chú nét đứt | Ghi chú | 3.1, 3.5, 3.6 | `Queue2_GemminiCmd.sv:190-191` |

---

## 5. Bảng tín hiệu liên quan

### 5.1 Giao tiếp (IO) của submodule `cmd_q` (`Queue2_GemminiCmd`)

Đây là **toàn bộ 108 cổng của chính module con** thực hiện F1 — không phải cổng
ngoài của `StoreController`. Cổng chia làm hai giao tiếp `Decoupled` chuẩn:
**nạp** (`io_enq_*`, chiều StoreController → `cmd_q`) và **nhả**
(`io_deq_*`, chiều `cmd_q` → StoreController). Bó `cmd_status_*` (37 trường mỗi
chiều) được gộp thành 1 dòng cho gọn — nội dung từng trường xem mục 3.7.

Các dòng đánh dấu **DEAD LOGIC** là cổng **ra** của `cmd_q` mà tại chỗ khởi tạo
trong file điều khiển cấp trên bị bỏ trống (không có mạch nào đọc giá trị đó):
bản thân `cmd_q` vẫn đọc/ghi các cổng này đúng chức năng, chỉ là không có ai
lấy giá trị đó để dùng.

Cột **"Nối với tín hiệu nào của StoreController"** cho biết: tại chỗ khởi tạo
`cmd_q` (`StoreController.sv:390-499`), cổng này được cắm vào đâu — một cổng
ngoài cùng tên của `StoreController`, một hằng số nối cứng, một wire nội bộ, hay
bị bỏ trống hoàn toàn.

| # | Signal | Dir (I/O) | Description | Nối với tín hiệu nào của StoreController |
|---|---|---|---|---|
| 1 | `clock` | In | [1b] Miền xung nhịp đồng bộ của `cmd_q`; mọi thanh ghi bên trong lấy mẫu tại cạnh lên | `clock` (cùng tên, truyền thẳng) |
| 2 | `reset` | In | [1b] Reset đồng bộ, tích cực mức cao — xoá `wrap`, `wrap_1`, `maybe_full` về 0 | `reset` (cùng tên, truyền thẳng) |
| | **— Giao tiếp nạp (enqueue): StoreController → `cmd_q`** | | | |
| 3 | `io_enq_valid` | In | [1b] Báo có một lệnh hợp lệ đang chờ nạp | `io_cmd_valid` |
| 4 | `io_enq_ready` | Out | [1b] Báo hàng đợi còn chỗ, sẵn sàng nhận (`= ~full`) | `io_cmd_ready` |
| 5 | `io_enq_bits_cmd_inst_funct` | In | [7b] Mã chức năng của lệnh — nội dung dùng để giải mã ở F2 | `io_cmd_bits_cmd_inst_funct` |
| 6 | `io_enq_bits_cmd_inst_rs2` | In | [5b] Chỉ số thanh ghi `rs2` gốc trong lệnh RoCC; được ghi vào ô nhớ nhưng phía nhả không đọc lại — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_rs2` |
| 7 | `io_enq_bits_cmd_inst_rs1` | In | [5b] Chỉ số thanh ghi `rs1` gốc; cùng tình trạng — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_rs1` |
| 8 | `io_enq_bits_cmd_inst_xd` | In | [1b] Cờ báo lệnh có ghi kết quả về thanh ghi đích — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_xd` |
| 9 | `io_enq_bits_cmd_inst_xs1` | In | [1b] Cờ báo lệnh có đọc `rs1` — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_xs1` |
| 10 | `io_enq_bits_cmd_inst_xs2` | In | [1b] Cờ báo lệnh có đọc `rs2` — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_xs2` |
| 11 | `io_enq_bits_cmd_inst_rd` | In | [5b] Chỉ số thanh ghi đích — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_rd` |
| 12 | `io_enq_bits_cmd_inst_opcode` | In | [7b] Trường opcode của lệnh mở rộng — **DEAD LOGIC** | `io_cmd_bits_cmd_inst_opcode` |
| 13 | `io_enq_bits_cmd_rs1` | In | [64b] Toán hạng 1 của lệnh — địa chỉ nền hoặc tham số cấu hình, tuỳ loại lệnh | `io_cmd_bits_cmd_rs1` |
| 14 | `io_enq_bits_cmd_rs2` | In | [64b] Toán hạng 2 của lệnh — kích thước khối, địa chỉ nội bộ, các cờ điều khiển | `io_cmd_bits_cmd_rs2` |
| 15 | `io_enq_bits_cmd_status_*` | In | [105b, 37 cổng] Bó trạng thái đặc quyền CPU, ghi thẳng vào ô nhớ để pass-through cho tầng dịch địa chỉ phía sau | `io_cmd_bits_cmd_status_*` — mỗi trường nối 1-1 cùng tên |
| 16 | `io_enq_bits_rob_id_valid` | In | [1b] Cờ báo `rob_id` hợp lệ | Hằng số `1'h1` — nối cứng, không lấy từ cổng ngoài nào |
| 17 | `io_enq_bits_rob_id_bits` | In | [6b] Định danh lệnh trong ROB, dùng để mở ô theo dõi và báo hoàn thành ở F6 | `io_cmd_bits_rob_id_bits` |
| 18 | `io_enq_bits_from_matmul_fsm` | In | [1b] Cờ nguồn gốc lệnh — do vòng lặp nhân ma trận sinh ra; phía nhả không đọc lại — **DEAD LOGIC** | `io_cmd_bits_from_matmul_fsm` |
| 19 | `io_enq_bits_from_conv_fsm` | In | [1b] Cờ nguồn gốc lệnh — do vòng lặp tích chập sinh ra; phía nhả không đọc lại — **DEAD LOGIC** | `io_cmd_bits_from_conv_fsm` |
| | **— Giao tiếp nhả (dequeue): `cmd_q` → StoreController** | | | |
| 20 | `io_deq_ready` | In | [1b] StoreController cho phép nhả lệnh đầu hàng trong chu kỳ này | Biểu thức tổ hợp theo `control_state` (không phải một cổng đơn — xem mục 3.5 và F4) |
| 21 | `io_deq_valid` | Out | [1b] Báo có lệnh hợp lệ đang ở đầu hàng (`= ~empty`) | Wire nội bộ `_cmd_q_io_deq_valid` (dùng lại ở F4 và trong `io_busy`) |
| 22 | `io_deq_bits_cmd_inst_funct` | Out | [7b] Mã chức năng của lệnh đầu hàng — StoreController đọc để giải mã (F2) | Wire nội bộ `_cmd_q_io_deq_bits_cmd_inst_funct` |
| 23 | `io_deq_bits_cmd_inst_rs2` | Out | [5b] Không được StoreController sử dụng — **DEAD LOGIC** | **Không nối** — để trống tại chỗ gọi |
| 24 | `io_deq_bits_cmd_inst_rs1` | Out | [5b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 25 | `io_deq_bits_cmd_inst_xd` | Out | [1b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 26 | `io_deq_bits_cmd_inst_xs1` | Out | [1b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 27 | `io_deq_bits_cmd_inst_xs2` | Out | [1b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 28 | `io_deq_bits_cmd_inst_rd` | Out | [5b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 29 | `io_deq_bits_cmd_inst_opcode` | Out | [7b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 30 | `io_deq_bits_cmd_rs1` | Out | [64b] Toán hạng 1 của lệnh đầu hàng — nguồn trực tiếp cho mọi phép tính địa chỉ trong suốt thời gian thi hành (F5) | Wire nội bộ `_cmd_q_io_deq_bits_cmd_rs1` |
| 31 | `io_deq_bits_cmd_rs2` | Out | [64b] Toán hạng 2 của lệnh đầu hàng — cùng vai trò với `cmd_rs1` | Wire nội bộ `_cmd_q_io_deq_bits_cmd_rs2` |
| 32 | `io_deq_bits_cmd_status_*` | Out | [105b, 37 cổng] Bó trạng thái đặc quyền CPU của lệnh đầu hàng, truyền thẳng nguyên khối sang `io_dma_req_bits_status_*` | `io_dma_req_bits_status_*` — mỗi trường nối 1-1 cùng tên |
| 33 | `io_deq_bits_rob_id_valid` | Out | [1b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 34 | `io_deq_bits_rob_id_bits` | Out | [6b] Định danh ROB của lệnh đầu hàng — StoreController dùng để mở ô theo dõi ở F6 | Wire nội bộ `_cmd_q_io_deq_bits_rob_id_bits` |
| 35 | `io_deq_bits_from_matmul_fsm` | Out | [1b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |
| 36 | `io_deq_bits_from_conv_fsm` | Out | [1b] Không được sử dụng — **DEAD LOGIC** | **Không nối** |

### 5.2 Giao tiếp (IO) của submodule `ram_ext` (`ram_2x274`)

Đi sâu thêm một cấp: bên trong `cmd_q` còn có **module lá** `ram_ext`, chính là
ô nhớ vật lý 2 dòng × 274 bit đã nhắc ở mục 0 và 3.1. Nó chỉ có **8 cổng**, ít
hơn hẳn `cmd_q` vì không mang theo cấu trúc lệnh — chỉ là một ô nhớ hai cổng
(dual-port: một cổng đọc, một cổng ghi) thuần tuý.

Cột **"Nối với tín hiệu nào của `Queue2_GemminiCmd`"** cho biết: tại chỗ khởi
tạo `ram_ext` bên trong `cmd_q` (`Queue2_GemminiCmd.sv:214-223`), cổng này được
cắm vào thanh ghi/dây nào của `cmd_q` — chính là các tín hiệu đã liệt kê ở mục 5.3.

| # | Signal | Dir (I/O) | Description | Nối với tín hiệu nào của `Queue2_GemminiCmd` |
|---|---|---|---|---|
| 1 | `R0_addr` | In | [1b] Địa chỉ đọc — chọn 1 trong 2 dòng để xuất ra `R0_data` | `wrap_1` — con trỏ đọc, luôn trỏ vào dòng chứa lệnh đầu hàng đợi |
| 2 | `R0_en` | In | [1b] Cho phép đọc — khi 0 thì `R0_data` trả về giá trị không xác định (`274'bx`) | Hằng số `1'h1` — nối cứng, cổng đọc **luôn luôn** tích cực |
| 3 | `R0_clk` | In | [1b] Xung nhịp cho cổng đọc — thực chất không dùng vì cổng đọc là tổ hợp | `clock` |
| 4 | `R0_data` | Out | [274b] Nội dung dòng được `R0_addr` trỏ tới — xuất ra tổ hợp, không qua thanh ghi | Nạp thẳng vào wire nội bộ `_ram_ext_R0_data` của `cmd_q`, rồi được tách thành toàn bộ `io_deq_bits_*` (mục 3.7) |
| 5 | `W0_addr` | In | [1b] Địa chỉ ghi — chọn 1 trong 2 dòng để nhận `W0_data` khi có xung nhịp và `W0_en = 1` | `wrap` — con trỏ ghi, đảo bit sau mỗi lần nạp (mục 3.3) |
| 6 | `W0_en` | In | [1b] Cho phép ghi — chỉ ghi thật khi bằng 1 tại cạnh lên `W0_clk` | `do_enq` — chỉ lên 1 khi có lệnh hợp lệ **và** hàng đợi còn chỗ |
| 7 | `W0_clk` | In | [1b] Xung nhịp cho cổng ghi — chính là xung nhịp thật của phép ghi đồng bộ | `clock` |
| 8 | `W0_data` | In | [274b] Dữ liệu sẽ được ghi vào dòng `W0_addr` tại cạnh lên `W0_clk` kế tiếp | Ghép nối (`{…}`) từ toàn bộ 51 trường `io_enq_bits_*` của `cmd_q`, đúng theo bản đồ bit mục 3.7 (`from_conv_fsm` là bit cao nhất, `cmd_inst_funct` là bit thấp nhất) |

Vì `ram_ext` chỉ có 2 dòng, `R0_addr`/`W0_addr` rộng **đúng 1 bit** — đây chính
là lý do `wrap`/`wrap_1` cũng chỉ cần rộng 1 bit (mục 3.2): con trỏ được thiết kế
vừa khít với độ rộng địa chỉ mà ô nhớ cần.

### 5.3 Tín hiệu nội bộ của hàng đợi

Đây là các thanh ghi và dây tổ hợp **bên trong** `cmd_q` (không phải cổng ngoài
của `cmd_q`, và không phải cổng của `ram_ext` — hai bảng ở mục 5.1 và 5.2), là
phần quyết định toàn bộ hành vi mô tả ở mục 3.

| Tín hiệu | Loại | Ý nghĩa | Vị trí RTL |
|---|---|---|---|
| `wrap` | Thanh ghi 1 bit, reset = 0 | **Con trỏ ghi**, đồng thời là địa chỉ ghi (`W0_addr`) của ô nhớ `ram_ext`. `wrap = 0` nghĩa là lần nạp kế tiếp sẽ ghi vào dòng 0; `wrap = 1` nghĩa là ghi vào dòng 1. Bị đảo bit (`wrap <= wrap − 1`) sau mỗi lần nạp thành công (mục 3.3) | `Queue2_GemminiCmd.sv:171` |
| `wrap_1` | Thanh ghi 1 bit, reset = 0 | **Con trỏ đọc**, đồng thời là địa chỉ đọc (`R0_addr`) của ô nhớ. Luôn trỏ vào dòng đang chứa lệnh ở **đầu hàng đợi** — chính là lệnh mà khối giải mã (F2) đang thấy. Bị đảo bit sau mỗi lần nhả thành công (mục 3.5) | `Queue2_GemminiCmd.sv:172` |
| `maybe_full` | Thanh ghi 1 bit, reset = 0 | Cờ ghi nhớ **thao tác gần nhất là nạp hay nhả**, dùng để phá thế hoà khi `wrap` và `wrap_1` trùng nhau (tình huống này xảy ra ở cả hai trường hợp rỗng và đầy — mục 3.2). `= 1` nếu thao tác gần nhất là nạp, `= 0` nếu là nhả. Chỉ cập nhật khi `do_enq ≠ do_deq`; giữ nguyên khi cả hai cùng xảy ra hoặc cùng không xảy ra (mục 3.6) | `Queue2_GemminiCmd.sv:173` |
| `ptr_match` | Dây tổ hợp | `= (wrap == wrap_1)`. Đúng khi hai con trỏ trùng nhau — bản thân tín hiệu này **không đủ** để biết hàng đang rỗng hay đầy, phải kết hợp thêm `maybe_full` (mục 3.2) | `Queue2_GemminiCmd.sv:174` |
| `empty` | Dây tổ hợp | `= ptr_match & ~maybe_full` — đúng khi hai con trỏ trùng nhau **và** thao tác gần nhất là nhả, tức hàng đợi không còn lệnh nào. Quyết định trực tiếp `io_deq_valid` | `Queue2_GemminiCmd.sv:175` |
| `full` | Dây tổ hợp | `= ptr_match & maybe_full` — đúng khi hai con trỏ trùng nhau **và** thao tác gần nhất là nạp, tức cả hai dòng đều đang chứa lệnh chưa được nhả. Quyết định trực tiếp `io_enq_ready` | `Queue2_GemminiCmd.sv:176` |
| `do_enq` | Dây tổ hợp | `= ~full & io_enq_valid` — điều kiện đủ để một phép nạp thực sự xảy ra ở cạnh lên đồng hồ kế tiếp: phải có lệnh hợp lệ trình tới **và** hàng đợi còn chỗ | `Queue2_GemminiCmd.sv:177` |
| `do_deq` | Dây tổ hợp | `= io_deq_ready & ~empty` — điều kiện đủ để một phép nhả thực sự xảy ra: khối điều khiển phải cho phép **và** hàng đợi phải có ít nhất một lệnh | `Queue2_GemminiCmd.sv:178` |
| `_ram_ext_R0_data` | Dây tổ hợp 274 bit | Đầu ra tổ hợp của `ram_ext`, đọc tại địa chỉ `wrap_1`. Đây chính là **nội dung đầy đủ của lệnh đầu hàng đợi** — nguồn gốc của mọi trường `io_deq_bits_*` sau khi được tách theo bản đồ bit ở mục 3.7. Có giá trị hợp lệ ngay trong cùng chu kỳ vì cổng đọc là tổ hợp, không qua thanh ghi trung gian (mục 3.4) | `Queue2_GemminiCmd.sv:170`, `ram_2x274.sv:33` |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | Con trỏ được cập nhật bằng phép **trừ 1** (`wrap <= wrap - 1'h1`, `Queue2_GemminiCmd.sv:187`) chứ không phải cộng 1 | Với con trỏ rộng đúng 1 bit, trừ 1 và cộng 1 cho kết quả giống hệt nhau (đều là phép đảo bit), nên hành vi vẫn đúng. Đây chỉ là dạng mã do công cụ sinh ra, không phải lỗi |
| 2 | Cổng đọc của ô nhớ là **tổ hợp**, không đồng bộ (`ram_2x274.sv:33`) | Độ trễ đọc bằng 0 — thuận lợi cho tốc độ, nhưng đường tổ hợp từ ô nhớ tới logic tính địa chỉ khá dài, cần lưu ý khi phân tích timing |
| 3 | `R0_en` bị nối cứng lên 1 (`Queue2_GemminiCmd.sv:216`) | Nhánh trả về giá trị không xác định (`274'bx`) trong `ram_2x274.sv:33` **không bao giờ được chọn**; ô nhớ luôn xuất dữ liệu của ô mà con trỏ đọc đang trỏ tới, kể cả khi hàng đợi rỗng. Việc dữ liệu đó có hợp lệ hay không do `io_deq_valid` quyết định |
| 4 | Ô nhớ được đánh dấu `// VCS coverage exclude_file` (`ram_2x274.sv:2`) | Khối này bị **loại khỏi thống kê coverage**. Cần nêu rõ trong phần phạm vi kiểm chứng của báo cáo, tránh hiểu nhầm là "đã phủ hết" |
| 5 | Hàng đợi chỉ có 2 ô | Nếu tầng trên phát lệnh mvout nhanh hơn tốc độ thi hành, `io_cmd_ready` sẽ hạ xuống 0 sau lệnh thứ ba. Kết hợp với giới hạn "một lệnh mvout tại một thời điểm" ở F6, đây là điểm nghẽn thông lượng chính |
| 6 | Nhóm `cmd_status_*` (105 bit) đi xuyên qua hàng đợi rồi ra thẳng yêu cầu DMA | Chiếm phần lớn bề rộng 274 bit của ô nhớ nhưng không tham gia bất kỳ phép tính nào bên trong StoreController |

---

## 7. Đối chiếu RTL — bảng kiểm tra

Mọi khẳng định trong tài liệu này đã được đối chiếu trực tiếp với mã nguồn
SystemVerilog. Bảng dưới đây liệt kê từng khẳng định và vị trí xác minh.

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | Hàng đợi có đúng 2 ô, mỗi ô 274 bit | `ram_2x274.sv:14` — `reg [273:0] Memory[0:1]` | ĐÚNG |
| 2 | `cmd_q` là instance của `Queue2_GemminiCmd` trong StoreController | `StoreController.sv:390` | ĐÚNG |
| 3 | `io_cmd_ready` chính là `io_enq_ready` của hàng đợi | `StoreController.sv:393` + `Queue2_GemminiCmd.sv:224` | ĐÚNG |
| 4 | `io_enq_ready = ~full` | `Queue2_GemminiCmd.sv:224` | ĐÚNG |
| 5 | `io_deq_valid = ~empty` | `Queue2_GemminiCmd.sv:225` | ĐÚNG |
| 6 | `empty = ptr_match & ~maybe_full`; `full = ptr_match & maybe_full` | `Queue2_GemminiCmd.sv:175-176` | ĐÚNG |
| 7 | `do_enq = ~full & io_enq_valid` | `Queue2_GemminiCmd.sv:177` | ĐÚNG |
| 8 | `do_deq = io_deq_ready & ~empty` | `Queue2_GemminiCmd.sv:178` | ĐÚNG |
| 9 | Con trỏ ghi đảo khi `do_enq`, con trỏ đọc đảo khi `do_deq` | `Queue2_GemminiCmd.sv:186-189` | ĐÚNG |
| 10 | `maybe_full` chỉ đổi khi `do_enq != do_deq` | `Queue2_GemminiCmd.sv:190-191` | ĐÚNG |
| 11 | Ba thanh ghi con trỏ/cờ đều reset về 0 | `Queue2_GemminiCmd.sv:180-184` | ĐÚNG |
| 12 | Ghi ô nhớ là đồng bộ theo `W0_clk`, kích hoạt bởi `W0_en = do_enq` | `ram_2x274.sv:15-17` + `Queue2_GemminiCmd.sv:220` | ĐÚNG |
| 13 | Đọc ô nhớ là tổ hợp, `R0_en` nối cứng lên 1 | `ram_2x274.sv:33` + `Queue2_GemminiCmd.sv:216` | ĐÚNG |
| 14 | Địa chỉ ghi là `wrap`, địa chỉ đọc là `wrap_1` | `Queue2_GemminiCmd.sv:215, 219` | ĐÚNG |
| 15 | `io_enq_bits_rob_id_valid` nối cứng `1'h1` | `StoreController.sv:442` | ĐÚNG |
| 16 | StoreController dùng `funct`, `rs1`, `rs2`, `rob_id_bits`, `status_*` từ đầu ra hàng đợi | `StoreController.sv:448, 456-457, 458-494, 496` | ĐÚNG |
| 17 | Các trường `inst_rs1/rs2/xd/xs1/xs2/rd/opcode`, `rob_id_valid`, `from_matmul_fsm`, `from_conv_fsm` bị bỏ trống | `StoreController.sv:449-455, 495, 497-498` | ĐÚNG |
| 18 | Bản đồ bit: `funct[6:0]`, `rs1[95:32]`, `rs2[159:96]`, `status[264:160]`, `rob_id_bits[271:266]` | `Queue2_GemminiCmd.sv:226, 234-236, 272-276` | ĐÚNG |
| 19 | Điều kiện nhả lệnh do StoreController quyết định, đặt tại một biểu thức duy nhất | `StoreController.sv:446` | ĐÚNG |
| 20 | `io_busy` có chứa điều kiện "hàng đợi còn lệnh" | `StoreController.sv:528` | ĐÚNG |
| 21 | Ô nhớ bị loại khỏi thống kê coverage | `ram_2x274.sv:2` | ĐÚNG |
| 22 | "Hàng đợi" = instance `cmd_q`, không phải riêng `ram_ext` | `StoreController.sv:390`, `Queue2_GemminiCmd.sv:214` | ĐÚNG |
| 23 | `cmd_tracker` (F6) là module khác, không phải "hàng đợi" | `StoreController.sv:500` (`DMACommandTracker_1`) | ĐÚNG |

**Kết luận kiểm tra:** 23/23 khẳng định khớp với RTL. Sơ đồ
`F1_TiepNhanVaDemLenh.drawio` có 12 khối chức năng, tất cả đều được đối chiếu ở
bảng mục 4.3 và không có khối nào không có căn cứ RTL.
