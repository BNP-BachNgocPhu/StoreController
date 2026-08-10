# F5 — Sinh chuỗi địa chỉ và tách lệnh thành nhiều beat

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F5** |
| Tên chức năng | Sinh chuỗi địa chỉ và tách lệnh thành nhiều beat (Address generation & beat sequencing) |
| Khối hiện thực | 6 bộ đếm quét + logic tổ hợp tính địa chỉ, trong thân `StoreController` |
| File RTL tham chiếu | `StoreController.sv` |
| Sơ đồ đi kèm | `F5_SinhDiaChiVaTachBeat.drawio` (2 sheet) |
| Chức năng liên quan | F2 (tham số lệnh), F3 (thanh ghi cấu hình), F4 (điều kiện phát), F6 (số beat dự kiến), F7 (đóng băng khi nghẽn) |

---

## 1. Mục đích

Đây là **chức năng phức tạp nhất và cũng là lý do tồn tại của StoreController**.

Phần mềm chỉ phát ra một lệnh duy nhất, đại ý: *"hãy ghi ma trận 8 hàng × 40 cột
đang nằm ở scratchpad ra bộ nhớ ngoài bắt đầu từ địa chỉ 0x2000"*. Nhưng đường
dữ liệu DMA mỗi lần chỉ chuyển được một mẩu nhỏ. Ai đó phải **bung lệnh CISC ấy
thành hàng chục yêu cầu DMA liên tiếp**, mỗi yêu cầu mang một cặp địa chỉ khác
nhau, và phải bảo đảm không sót, không trùng, không lệch một phần tử nào.

Chức năng F5 làm đúng việc đó. Nó gồm hai phần gắn chặt nhau:

| Phần | Nhiệm vụ |
|---|---|
| **Bộ đếm quét** (phần tuần tự) | Ghi nhớ "đang ở beat thứ mấy" và tiến lên đúng một bước sau mỗi lần bắt tay thành công |
| **Logic tính địa chỉ** (phần tổ hợp) | Từ giá trị bộ đếm hiện tại, tính ra ngay địa chỉ đích, địa chỉ nguồn và các cờ điều khiển của beat đó |

Một điểm thiết kế đáng chú ý: **không có thanh ghi đệm nào giữ nội dung yêu cầu**.
Nội dung yêu cầu được tính lại từ đầu ở mỗi chu kỳ, hoàn toàn bằng logic tổ hợp.
Điều đó khả thi vì mọi nguồn đầu vào đều ổn định: lệnh nằm yên ở đầu hàng đợi
(F1), thanh ghi cấu hình đã chốt (F3), và bộ đếm chỉ đổi khi có bắt tay thành công.

---

## 2. Điều kiện kích hoạt

| Sự kiện | Điều kiện | Vị trí RTL |
|---|---|---|
| Tính nội dung yêu cầu | **Luôn luôn** — logic tổ hợp, không có điều kiện | `StoreController.sv:514-527` |
| Trình yêu cầu ra ngoài | `io_dma_req_valid` — do F4 quyết định theo trạng thái và giá trị bộ đếm | `StoreController.sv:229` |
| Tiến bộ đếm lên một bước | **fire** = `io_dma_req_ready & io_dma_req_valid` | `StoreController.sv:238`, `:317`, `:332`, `:346`, `:348` |

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Tách theo chiều ngang — khái niệm "block"

Đường dữ liệu mỗi lần chỉ chuyển được tối đa **32 phần tử**. Con số 32 là hằng
số cứng trong bản RTL này (`7'h20` tại `StoreController.sv:221-222`, `6'h20` tại
`:524`), tương ứng bề rộng một hàng của mảng tính toán trong bản dựng đang khảo sát.

Nếu ma trận rộng hơn 32 cột, mỗi hàng bị chia thành nhiều **mảnh** (block):

```
blocks = ⌈ số_cột / 32 ⌉
```

Phần cứng tính bằng phép chia và phép lấy dư (`StoreController.sv:221-222`):

| Bước | Biểu thức RTL | Ý nghĩa |
|---|---|---|
| Phần dư | `_blocks_T_1 = rs2[38:32] % 7'h20` | Số cột lẻ ở mảnh cuối |
| Số mảnh | `_blocks_T_3 = rs2[38:32] / 7'h20 + (\|_blocks_T_1[5:0])` | Thương, cộng 1 nếu còn dư |
| Mảnh cuối | `_last_block_T = _blocks_T_3 - 1` | Chỉ số của mảnh cuối cùng |

Mỗi beat mang theo hai trường mô tả mảnh của nó:

| Trường | Giá trị | Vị trí RTL |
|---|---|---|
| `io_dma_req_bits_block` | Chỉ số mảnh hiện tại, chính là `block_counter` | `StoreController.sv:525` |
| `io_dma_req_bits_len` | `32` với các mảnh giữa; `((số_cột − 1) mod 32) + 1` với mảnh cuối | `StoreController.sv:524` |

**Ví dụ** với `số_cột = 40`: `blocks = ⌈40/32⌉ = 2`; beat mảnh 0 có `len = 32`,
beat mảnh 1 có `len = ((40−1) mod 32) + 1 = 8`. Tổng 40 phần tử, khớp đúng.

### 3.2 Sáu bộ đếm quét

| Bộ đếm | Độ rộng | Dùng cho chế độ | Ý nghĩa | Dòng khai báo | Dòng reset |
|---|---|---|---|---|---|
| `row_counter` | 12 bit | Tuyến tính, 1-D | Chỉ số hàng đang xử lý | `StoreController.sv:194` | `:280` |
| `block_counter` | 8 bit | Tuyến tính, 1-D | Chỉ số mảnh trong hàng | `StoreController.sv:195` | `:281` |
| `porow_counter` | 8 bit | Pooling, 1-D | Chỉ số hàng điểm ảnh **đầu ra** | `StoreController.sv:205` | `:291` |
| `pocol_counter` | 8 bit | Pooling, 1-D | Chỉ số cột điểm ảnh **đầu ra** | `StoreController.sv:206` | `:292` |
| `wrow_counter` | 2 bit | Pooling | Chỉ số hàng trong **cửa sổ pooling** | `StoreController.sv:207` | `:293` |
| `wcol_counter` | 2 bit | Pooling | Chỉ số cột trong cửa sổ pooling | `StoreController.sv:208` | `:294` |

Tất cả đều là **bộ đếm vòng**: khi chạm giá trị cực đại thì tự quay về 0 thay vì
tràn. Chính sự kiện quay về 0 này được F4 dùng làm dấu hiệu kết thúc lệnh.

### 3.3 Ba kiểu lồng bộ đếm

Tuỳ chế độ, các bộ đếm được lồng vào nhau theo ba cách khác nhau:

**a) Chế độ tuyến tính** (`pool_stride = 0`, `pool_size = 0`) — `StoreController.sv:317-319`

| Bộ đếm | Tăng khi nào | Quay về 0 tại | Vai trò |
|---|---|---|---|
| `block_counter` | **Mỗi beat** | `blocks − 1` | Vòng trong |
| `row_counter` | Khi `block_counter` đang ở mảnh cuối | `số_hàng − 1` | Vòng ngoài |

**b) Chế độ 1-D** (`pool_size ≠ 0`, `pool_stride = 0`) — `StoreController.sv:318`, `:340-343`

| Bộ đếm | Tăng khi nào | Quay về 0 tại | Vai trò |
|---|---|---|---|
| `row_counter` | **Mỗi beat** (không phụ thuộc `block_counter`) | `pool_orows × pool_ocols − 1` | Địa chỉ **đọc** — chạy tuần tự |
| `pocol_counter` | **Mỗi beat** | `pool_ocols − 1` | Địa chỉ **ghi** — cột trên lưới |
| `porow_counter` | Khi `pocol_counter` ở cột cuối | `pool_orows − 1` | Địa chỉ **ghi** — hàng trên lưới |

Đây là điểm làm nên bản chất của chế độ 1-D: **đọc tuần tự nhưng ghi rải theo
lưới 2 chiều**. Một dãy hàng liên tiếp trong bộ nhớ cục bộ được trải ra thành một
ảnh `pool_orows × pool_ocols` trong bộ nhớ ngoài.

**c) Chế độ pooling** (`pool_stride ≠ 0`) — `StoreController.sv:333-337`, `:346-349`

Bốn bộ đếm lồng nhau, thứ tự từ trong ra ngoài:

| Thứ tự | Bộ đếm | Tăng khi nào | Quay về 0 tại |
|---|---|---|---|
| 1 (trong cùng) | `wcol_counter` | **Mỗi beat** | `pool_size − 1` |
| 2 | `wrow_counter` | Khi `wcol` ở giá trị cuối | `pool_size − 1` |
| 3 | `pocol_counter` | Khi cả `wrow` và `wcol` ở giá trị cuối (hết một cửa sổ) | `pool_pocols − 1` |
| 4 (ngoài cùng) | `porow_counter` | Khi `pocol` ở giá trị cuối **và** hết một cửa sổ | `pool_porows − 1` |

Diễn giải theo ngôn ngữ thuật toán: hai bộ đếm ngoài duyệt lần lượt **từng điểm
ảnh đầu ra**, hai bộ đếm trong duyệt **từng phần tử trong cửa sổ pooling** của
điểm ảnh đó.

### 3.4 Ba công thức tính địa chỉ đích (`vaddr`)

Cả ba nằm gọn trong một biểu thức tại `StoreController.sv:514`:

| Điều kiện chọn nhánh | Công thức | Nguồn bước nhảy |
|---|---|---|
| `dst_is_spad = 1` | `rs1[31:0] + row_counter × rs1[63:32]` | Từ chính lệnh (`rs1[63:32]`) |
| `pool_stride ≠ 0` **hoặc** `mvout_1d_enabled` | `rs1[39:0] + (porow_counter × pool_out_dim + pocol_counter) × stride` | Thanh ghi `stride` |
| Còn lại (tuyến tính) | `rs1[39:0] + row_counter × stride` | Thanh ghi `stride` |

Điều kiện của nhánh thứ hai được đặt tên riêng là `_io_dma_req_bits_vaddr_T`
(`StoreController.sv:230`).

Nhánh thứ hai đáng chú ý nhất: địa chỉ **không** tính theo số thứ tự beat, mà
tính theo **toạ độ của điểm ảnh đầu ra** `(porow, pocol)` trên một ảnh có bề rộng
`pool_out_dim`. Đây là lý do cả pooling lẫn chế độ 1-D đều dùng chung công thức
này — cả hai đều sinh ra một ảnh đầu ra 2 chiều.

### 3.5 Địa chỉ nguồn trong bộ nhớ cục bộ (`laddr`)

`laddr` là một bó tín hiệu mô tả nơi cần lấy dữ liệu:

| Trường | Nguồn | Vị trí RTL |
|---|---|---|
| `is_acc_addr` | `_GEN_9 \| rs2[31]` — lấy từ accumulator thay vì scratchpad | `StoreController.sv:515` |
| `accumulate` | `_GEN_9 \| rs2[30]` | `StoreController.sv:516` |
| `read_full_acc_row` | `_GEN_9 \| rs2[29]` | `StoreController.sv:232`, `:517` |
| `garbage` (12 bit) | `rs2[25:14]` — truyền thẳng, **không** bị `_GEN_9` tác động | `StoreController.sv:518` |
| `garbage_bit` | `_GEN_9 \| rs2[13]` | `StoreController.sv:519` |
| `data` (13 bit) | Hai công thức, xem dưới | `StoreController.sv:520` |

Trường `data` có hai nhánh (`StoreController.sv:520`):

| Chế độ | Công thức |
|---|---|
| Không pooling (tuyến tính, 1-D) | `rs2[12:0] + block_counter × 32 + row_counter` |
| Pooling | `rs2[12:0] + orow × pool_ocols + ocol` |

Công thức nhánh thứ nhất tiết lộ **cách sắp xếp dữ liệu trong bộ nhớ cục bộ**:
các mảnh 32 cột của một ma trận rộng được **xếp chồng theo chiều dọc**, mảnh sau
cách mảnh trước đúng 32 hàng.

### 3.6 Xử lý vùng đệm bằng "địa chỉ rác" — điểm tinh tế nhất của F5

Khi làm pooling, cửa sổ trượt tới sát rìa ảnh sẽ thò ra ngoài. Phần thò ra đó
theo lý thuyết phải được coi là giá trị 0 (zero padding). Câu hỏi là: phần cứng
xử lý chuyện này thế nào?

**Bước 1 — tính toạ độ thực trên ảnh đầu vào** (`StoreController.sv:214`, `:218`):

```
orow = porow_counter × pool_stride + wrow_counter − pool_upad
ocol = pocol_counter × pool_stride + wcol_counter − pool_lpad
```

**Bước 2 — kiểm tra bốn điều kiện vượt biên** (`StoreController.sv:224`, tín
hiệu `_GEN_8`):

| # | Điều kiện | Ý nghĩa |
|---|---|---|
| 1 | `porow × pool_stride + wrow  <  pool_upad` | Toạ độ hàng bị âm — rơi vào đệm phía trên |
| 2 | `pocol × pool_stride + wcol  <  pool_lpad` | Toạ độ cột bị âm — rơi vào đệm phía trái |
| 3 | `orow ≥ pool_orows` | Vượt quá cạnh dưới của ảnh |
| 4 | `ocol ≥ pool_ocols` | Vượt quá cạnh phải của ảnh |

Hai điều kiện đầu được viết ở dạng "so sánh **trước khi** trừ" thay vì kiểm tra
kết quả âm, vì phép trừ ở đây là phép trừ **không dấu** — kết quả âm sẽ bị quấn
vòng thành một số rất lớn chứ không mang dấu.

**Bước 3 — ép về địa chỉ rác.** Tín hiệu `_GEN_9 = pool_stride ≠ 0 & _GEN_8`
(`StoreController.sv:231`) được đưa vào cửa **hoặc** của bốn cờ và cửa chọn của
trường `data`:

| Trường | Giá trị khi vượt biên |
|---|---|
| `data` | `13'h1FFF` (toàn bit 1) |
| `is_acc_addr` | bị đẩy lên **1** |
| `accumulate` | bị đẩy lên **1** |
| `read_full_acc_row` | bị đẩy lên **1** |
| `garbage_bit` | bị đẩy lên **1** |
| `garbage` (12 bit) | **giữ nguyên** giá trị từ `rs2[25:14]` |

Mẫu bit "toàn 1" này là một quy ước được khối phía sau nhận diện: nó hiểu đây
**không phải địa chỉ thật**, nên trả về giá trị 0 thay vì đi đọc bộ nhớ.

**Kết quả:** phép pooling ở rìa ảnh cho kết quả đúng mà **không cần bất kỳ mạch
xử lý biên riêng nào** — không cần bộ đệm biên, không cần trạng thái đặc biệt
trong máy trạng thái, không cần rẽ nhánh trong vòng đếm. Toàn bộ chi phí chỉ là
bốn phép so sánh và vài cửa hoặc.

### 3.7 Hai cờ điều khiển pooling gửi kèm mỗi beat

| Cờ | Biểu thức | Vị trí RTL |
|---|---|---|
| `pool_en` | `pool_stride ≠ 0  &  (wrow_counter ≠ 0 \|\| wcol_counter ≠ 0)` | `StoreController.sv:526` |
| `store_en` | Pooling: `wrow = pool_size − 1 & wcol = pool_size − 1`<br>Không pooling: `block_counter = mảnh cuối` | `StoreController.sv:527` |

Ý nghĩa của chúng theo ngôn ngữ dễ hiểu:

| Cờ | Bằng 0 nghĩa là | Bằng 1 nghĩa là |
|---|---|---|
| `pool_en` | Đây là **phần tử đầu tiên** của cửa sổ → hãy **khởi tạo** giá trị tích luỹ | Đây là phần tử tiếp theo → hãy **gộp vào** giá trị đang tích luỹ |
| `store_en` | Beat này chỉ gom dữ liệu, **chưa** ghi ra bộ nhớ | Beat này **chốt kết quả**, hãy ghi thật ra bộ nhớ |

Ở chế độ không pooling, `store_en` bật tại mảnh cuối của mỗi hàng — nghĩa là
khối DMA gom đủ các mảnh của một hàng rồi mới ghi ra một lần.

### 3.8 Tham số hậu xử lý đi kèm mỗi beat

Hai trường sau được gắn **nguyên vẹn vào mọi yêu cầu**, không phụ thuộc bộ đếm:

| Trường | Bằng | Vị trí RTL |
|---|---|---|
| `io_dma_req_bits_acc_act` | Thanh ghi `activation` | `StoreController.sv:522` |
| `io_dma_req_bits_acc_scale` | Thanh ghi `acc_scale` | `StoreController.sv:523` |

Chúng báo cho đường đọc accumulator biết cần **áp hàm kích hoạt và nhân hệ số tỉ
lệ** trước khi đưa dữ liệu ra ngoài. Nhờ vậy một lệnh mvout từ accumulator vừa
xuất dữ liệu vừa thực hiện lượng tử hoá và kích hoạt trong cùng một lượt, không
cần lệnh riêng.

### 3.9 Tổng số beat của một lệnh

| Chế độ | Số beat | Vị trí RTL |
|---|---|---|
| Tuyến tính | `số_hàng × blocks` | `StoreController.sv:506` |
| 1-D | `pool_orows × pool_ocols` | `StoreController.sv:226`, `:506` |
| Pooling | `pool_porows × pool_pocols × pool_size²` | `StoreController.sv:506` |

Ba công thức này được tính ngay tại chỗ nối sang khối theo dõi lệnh, để nạp vào
bộ đếm ngược của F6.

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

Chức năng này có **hai sơ đồ**, đặt trong cùng một file draw.io dưới dạng hai sheet.

> **[CHÈN HÌNH F5.1]** — *Vòng sinh chuỗi yêu cầu DMA*
>
> File nguồn draw.io: `F5_SinhDiaChiVaTachBeat.drawio`, sheet 1

> **[CHÈN HÌNH F5.2]** — *Tính địa chỉ cho một beat*
>
> File nguồn draw.io: `F5_SinhDiaChiVaTachBeat.drawio`, sheet 2

### 4.3 Đối chiếu sơ đồ với phần mô tả

**Sheet 1 — Vòng sinh chuỗi yêu cầu DMA**

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU (từ F4) | Bo tròn | 2 | `StoreController.sv:308` |
| Chọn nhóm bộ đếm theo chế độ | Chữ nhật | 3.3 | `StoreController.sv:209`, `:317`, `:333` |
| Đóng gói 1 yêu cầu DMA | Hình bình hành | 3.1, 3.4–3.8 | `StoreController.sv:514-527` |
| DMA nhận ? | Thoi | 2 | `StoreController.sv:238` |
| Đóng băng yêu cầu và bộ đếm | Chữ nhật | 3.1 (mở đầu), F7 | `StoreController.sv:317`, `:332` |
| ↺ | Elipse | — | — |
| Tăng bộ đếm theo thứ tự lồng | Chữ nhật | 3.2, 3.3 | `StoreController.sv:317-319`, `:332-349` |
| Mọi bộ đếm đã về 0 ? | Thoi | 3.2 | `StoreController.sv:265`, `:266` |
| → Nhả lệnh, về IDLE (F4) | Bo tròn | 3.9 | `StoreController.sv:302-303`, `:446` |
| Ghi chú nét đứt | Ghi chú | 3.2 | `StoreController.sv:229` |

**Sheet 2 — Tính địa chỉ cho một beat**

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU — 1 beat | Bo tròn | — | — |
| `dst_is_spad` ? | Thoi | 3.4 | `StoreController.sv:220`, `:514` |
| `vaddr = rs1[31:0] + row × rs1[63:32]` | Chữ nhật | 3.4 nhánh 1 | `StoreController.sv:514` |
| pooling hoặc 1-D ? | Thoi | 3.4 | `StoreController.sv:230` |
| `vaddr = rs1[39:0] + (porow×out_dim + pocol) × stride` | Chữ nhật | 3.4 nhánh 2 | `StoreController.sv:514` |
| `vaddr = rs1[39:0] + row × stride` | Chữ nhật | 3.4 nhánh 3 | `StoreController.sv:514` |
| Đang pooling ? | Thoi | 3.5 | `StoreController.sv:520` |
| `laddr = rs2[12:0] + block×32 + row` | Chữ nhật | 3.5 | `StoreController.sv:520` |
| Toạ độ rơi vào đệm hoặc ra ngoài ảnh ? | Thoi | 3.6 bước 2 | `StoreController.sv:224` |
| `laddr = ĐỊA CHỈ RÁC: data = 0x1FFF, 4 cờ = 1` | Chữ nhật | 3.6 bước 3 | `StoreController.sv:231`, `:515-520` |
| `laddr = rs2[12:0] + orow×ocols + ocol` | Chữ nhật | 3.5, 3.6 bước 1 | `StoreController.sv:214`, `:218`, `:520` |
| Gửi yêu cầu: `vaddr, laddr, len, block, acc_act, acc_scale, pool_en, store_en` | Hình bình hành | 3.1, 3.7, 3.8 | `StoreController.sv:522-527` |
| → Beat kế tiếp | Bo tròn | — | — |
| Ghi chú nét đứt | Ghi chú | 3.6 | `StoreController.sv:224`, `:231` |

---

## 5. Bảng tín hiệu liên quan

### 5.1 Các cổng ra tạo thành một yêu cầu DMA

| Cổng | Độ rộng | Nội dung | Dòng khai báo | Dòng gán |
|---|---|---|---|---|
| `io_dma_req_bits_vaddr` | 40 | Địa chỉ trong bộ nhớ ngoài | `StoreController.sv:121` | `:514` |
| `io_dma_req_bits_laddr_is_acc_addr` | 1 | Nguồn là accumulator | `StoreController.sv:122` | `:515` |
| `io_dma_req_bits_laddr_accumulate` | 1 | Chế độ cộng dồn | `StoreController.sv:123` | `:516` |
| `io_dma_req_bits_laddr_read_full_acc_row` | 1 | Đọc nguyên hàng accumulator | `StoreController.sv:124` | `:517` |
| `io_dma_req_bits_laddr_garbage` | 12 | Truyền thẳng từ lệnh | `StoreController.sv:125` | `:518` |
| `io_dma_req_bits_laddr_garbage_bit` | 1 | Cờ địa chỉ không hợp lệ | `StoreController.sv:126` | `:519` |
| `io_dma_req_bits_laddr_data` | 13 | Chỉ số hàng trong bộ nhớ cục bộ | `StoreController.sv:127` | `:520` |
| `io_dma_req_bits_dest` | 1 | Đích là scratchpad | `StoreController.sv:128` | `:521` |
| `io_dma_req_bits_acc_act` | 3 | Mã hàm kích hoạt | `StoreController.sv:129` | `:522` |
| `io_dma_req_bits_acc_scale` | 36 | Hệ số nhân tỉ lệ | `StoreController.sv:130` | `:523` |
| `io_dma_req_bits_len` | 16 | Số phần tử của beat này | `StoreController.sv:131` | `:524` |
| `io_dma_req_bits_block` | 8 | Chỉ số mảnh | `StoreController.sv:132` | `:525` |
| `io_dma_req_bits_pool_en` | 1 | Gộp vào giá trị tích luỹ | `StoreController.sv:170` | `:526` |
| `io_dma_req_bits_store_en` | 1 | Chốt kết quả, ghi thật | `StoreController.sv:171` | `:527` |

### 5.2 Tín hiệu trung gian quan trọng

| Tín hiệu | Ý nghĩa | Vị trí RTL |
|---|---|---|
| `_blocks_T_3` | Số mảnh `blocks` | `StoreController.sv:222` |
| `_last_block_T` / `_GEN_10` | Chỉ số mảnh cuối | `StoreController.sv:233-234` |
| `_orow_T_2` | Toạ độ hàng trên ảnh đầu vào | `StoreController.sv:214` |
| `_ocol_T_2` | Toạ độ cột trên ảnh đầu vào | `StoreController.sv:218` |
| `_GEN_8` | Toạ độ vượt biên (4 điều kiện) | `StoreController.sv:224` |
| `_GEN_9` | Vượt biên **và** đang pooling → ép địa chỉ rác | `StoreController.sv:231` |
| `mvout_1d_rows` | `pool_orows × pool_ocols` | `StoreController.sv:226` |
| `_last_row_T_26` | `pool_size − 1` | `StoreController.sv:236` |
| `_io_dma_req_bits_vaddr_T` | Đang pooling hoặc 1-D | `StoreController.sv:230` |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | Nội dung yêu cầu là **logic tổ hợp thuần**, không có thanh ghi đệm | Tiết kiệm hơn 100 flip-flop, nhưng tạo ra một đường tổ hợp rất dài: ô nhớ hàng đợi → giải mã → nhân/cộng địa chỉ → cổng ra. Đây là ứng viên đường tới hạn khi phân tích timing |
| 2 | Hằng số 32 được nhúng cứng trong RTL | Nếu bề rộng mảng tính toán thay đổi, các biểu thức `:221`, `:222`, `:235`, `:520`, `:524` đều phải sinh lại. Không có tham số nào điều chỉnh được lúc chạy |
| 3 | Phép trừ `− pool_upad` / `− pool_lpad` là phép **không dấu** | Đó là lý do phải có hai điều kiện so sánh riêng ở `:224` để bắt trường hợp toạ độ âm. Đây là điểm dễ sai nếu viết lại RTL bằng tay |
| 4 | Trường `garbage` (12 bit) **không** bị ép về giá trị rác | Chỉ 4 cờ và trường `data` bị ép. Cần chú ý khi viết mô hình tham chiếu để so sánh |
| 5 | Chế độ pooling và 1-D dùng chung nhánh `vaddr` thứ hai | Một thay đổi ở nhánh này ảnh hưởng cả hai chế độ |
| 6 | Chế độ 1-D dùng `row_counter` cho địa chỉ đọc và `porow`/`pocol` cho địa chỉ ghi **cùng lúc** | Đây là chế độ duy nhất mà hai nhóm bộ đếm chạy song song; dễ bỏ sót khi viết kịch bản kiểm tra |
| 7 | Số beat lớn nhất bị giới hạn bởi độ rộng bộ đếm ngược của F6 (14 bit) | Lệnh có nhiều hơn 16383 beat sẽ đếm sai. Với `số_hàng` tối đa 63 và `blocks` tối đa 4 thì không thể xảy ra ở chế độ tuyến tính, nhưng chế độ pooling `porows × pocols × size²` có thể vượt nếu tham số cấu hình bất thường |

---

## 7. Đối chiếu RTL — bảng kiểm tra

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | `blocks = ⌈cols/32⌉`, tính bằng chia + dư | `StoreController.sv:221-222` | ĐÚNG |
| 2 | `len` = 32 với mảnh giữa, `((cols−1) mod 32)+1` với mảnh cuối | `StoreController.sv:235`, `:524` | ĐÚNG |
| 3 | `io_dma_req_bits_block = block_counter` | `StoreController.sv:525` | ĐÚNG |
| 4 | Có đúng 6 bộ đếm quét | `StoreController.sv:194`, `:195`, `:205`, `:206`, `:207`, `:208` | ĐÚNG |
| 5 | Cả 6 bộ đếm đều reset về 0 | `StoreController.sv:280-281`, `:291-294` | ĐÚNG |
| 6 | Chế độ tuyến tính: `block` tăng mỗi beat, `row` tăng khi `block` ở mảnh cuối | `StoreController.sv:318-319` | ĐÚNG |
| 7 | Chế độ 1-D: `row` tăng mỗi beat, không phụ thuộc `block` | `StoreController.sv:318` — nhánh `mvout_1d_enabled` | ĐÚNG |
| 8 | Chế độ 1-D: `pocol` tăng mỗi beat, `porow` tăng khi `pocol` ở cột cuối | `StoreController.sv:340-343` | ĐÚNG |
| 9 | Pooling: thứ tự lồng `wcol → wrow → pocol → porow` | `StoreController.sv:333-337`, `:346-349` | ĐÚNG |
| 10 | `wcol` tăng mỗi beat khi pooling | `StoreController.sv:348-349` | ĐÚNG |
| 11 | `wrow` tăng khi `wcol` ở giá trị cuối | `StoreController.sv:346-347` | ĐÚNG |
| 12 | Ba công thức `vaddr` nằm trong một biểu thức | `StoreController.sv:514` | ĐÚNG |
| 13 | Điều kiện nhánh 2 là `pool_stride ≠ 0 \| mvout_1d_enabled` | `StoreController.sv:230` | ĐÚNG |
| 14 | `laddr.data` nhánh không pooling = `rs2[12:0] + block×32 + row` | `StoreController.sv:520` | ĐÚNG |
| 15 | `laddr.data` nhánh pooling = `rs2[12:0] + orow×pool_ocols + ocol` | `StoreController.sv:520` | ĐÚNG |
| 16 | `orow` / `ocol` tính theo công thức ở mục 3.6 bước 1 | `StoreController.sv:211-214`, `:215-218` | ĐÚNG |
| 17 | `_GEN_8` gồm đúng 4 điều kiện vượt biên | `StoreController.sv:224` | ĐÚNG |
| 18 | `_GEN_9 = pool_stride ≠ 0 & _GEN_8` | `StoreController.sv:231` | ĐÚNG |
| 19 | Địa chỉ rác: `data = 0x1FFF` và 4 cờ bị đẩy lên 1 | `StoreController.sv:515`, `:516`, `:232`, `:519`, `:520` | ĐÚNG |
| 20 | Trường `garbage` 12 bit **không** bị ép | `StoreController.sv:518` — không có `_GEN_9` | ĐÚNG |
| 21 | `pool_en = pool_stride ≠ 0 & (\|{wrow, wcol})` | `StoreController.sv:526` | ĐÚNG |
| 22 | `store_en` có hai nhánh theo `pool_stride` | `StoreController.sv:527` | ĐÚNG |
| 23 | `acc_act` / `acc_scale` gắn nguyên vẹn vào mọi beat | `StoreController.sv:522-523` | ĐÚNG |
| 24 | Ba công thức tổng số beat | `StoreController.sv:506` | ĐÚNG |
| 25 | `mvout_1d_rows = pool_orows × pool_ocols` | `StoreController.sv:226` | ĐÚNG |
| 26 | Bộ đếm chỉ cập nhật khi **fire** | `StoreController.sv:317`, `:332`, `:346`, `:348` | ĐÚNG |

### 7.1 Kiểm chứng bằng mô phỏng

| Hạng mục | Nội dung |
|---|---|
| Công cụ | Verilator 5.022 |
| File biên dịch | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |

**a) Chế độ tuyến tính** — `stride = 0x80`, lệnh `rows = 8`, `cols = 40`,
địa chỉ nền `0x2000`, địa chỉ cục bộ nền `0x100`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Tổng số beat = `rows × blocks` | 16 | 16 | **PASS** |
| `len` của mảnh 0 | 32 | 32 | **PASS** |
| `len` của mảnh cuối = `((40−1) mod 32)+1` | 8 | 8 | **PASS** |
| `store_en` tại mảnh 0 | 0 | 0 | **PASS** |
| `store_en` tại mảnh cuối | 1 | 1 | **PASS** |
| `vaddr` beat 0 và beat 1 bằng nhau (cùng một hàng) | `0x2000` | `0x2000` | **PASS** |
| `vaddr` beat 2 = nền + `stride` | `0x2080` | `0x2080` | **PASS** |
| `laddr` beat 1 = nền + 32 (mảnh sau cách 32 hàng) | `0x120` | `0x120` | **PASS** |
| `laddr` beat 2 = nền + 1 (sang hàng mới) | `0x101` | `0x101` | **PASS** |
| `laddr` beat 15 = nền + 32 + 7 | `0x127` | `0x127` | **PASS** |

**b) Chế độ pooling** — `pool_stride = 1`, `pool_size = 2`, `porows = pocols = 2`,
`orows = ocols = 4`, `pool_out_dim = 4`, `stride = 0x10`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Tổng số beat = `porows × pocols × size²` | 16 | 16 | **PASS** |
| `laddr` đúng công thức `nền + orow×ocols + ocol` ở **cả 16 beat** | khớp | khớp 16/16 | **PASS** |
| `vaddr` đúng công thức `nền + (porow×out_dim + pocol) × stride` ở cả 16 beat | khớp | khớp 16/16 | **PASS** |
| `pool_en = 0` **chỉ** tại phần tử đầu mỗi cửa sổ | khớp | khớp | **PASS** |
| `store_en = 1` **chỉ** tại phần tử cuối mỗi cửa sổ | khớp | khớp | **PASS** |
| Thứ tự lồng `wcol → wrow → pocol → porow` | beat cuối `laddr = 0x20A` | `0x20A` | **PASS** |

**c) Pooling có vùng đệm** — thêm `pool_upad = 1`, `pool_lpad = 1`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| `laddr.data` của beat 0 (rơi vào đệm) | `0x1FFF` | `0x1FFF` | **PASS** |
| `is_acc_addr` bị đẩy lên 1 | 1 | 1 | **PASS** |
| `accumulate` bị đẩy lên 1 | 1 | 1 | **PASS** |
| `read_full_acc_row` bị đẩy lên 1 | 1 | 1 | **PASS** |
| `garbage_bit` bị đẩy lên 1 | 1 | 1 | **PASS** |
| Beat 3 (`wrow = wcol = 1`) là địa chỉ thật | `0x300` | `0x300` | **PASS** |
| Tổng số beat rơi vào vùng đệm | 7 | 7 | **PASS** |

Con số 7 khớp với tính toán lý thuyết: trong 16 tổ hợp `(porow, pocol, wrow, wcol)`,
có 4 tổ hợp thoả `porow = wrow = 0` và 4 tổ hợp thoả `pocol = wcol = 0`, trùng
nhau 1 tổ hợp → `4 + 4 − 1 = 7`.

**d) Chế độ 1-D** — `pool_size = 1`, `pool_stride = 0`, `orows = 2`, `ocols = 3`,
`pool_out_dim = 8`, `stride = 0x10`:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Tổng số beat = `orows × ocols` | 6 | 6 | **PASS** |
| `laddr` tăng tuyến tính (`nền + row_counter`) ở cả 6 beat | khớp | khớp 6/6 | **PASS** |
| `vaddr` rải theo lưới 2 chiều ở cả 6 beat | khớp | khớp 6/6 | **PASS** |
| `pool_en` luôn bằng 0 | 0 | 0 | **PASS** |

**Kết luận kiểm tra:** 26/26 khẳng định khớp với RTL, và 27/27 phép kiểm tra mô
phỏng đều PASS. Hai sơ đồ trong `F5_SinhDiaChiVaTachBeat.drawio` có tổng 22 khối
chức năng, tất cả đều được đối chiếu ở bảng mục 4.3.
