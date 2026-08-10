# Kiểm tra sơ đồ: sodokhoi_1_command_decode_classify.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `document/StoreController/StoreController.sv` — đọc toàn bộ 534 dòng. Các neo chính đã dùng:
  `sv:185-189` (wire `_cmd_q_io_deq_*`), `sv:220` (`dst_is_spad`), `sv:225` (`DoConfig`),
  `sv:229` (`io_dma_req_valid_0`), `sv:237` (`cmd_tracker_io_alloc_valid`),
  `sv:305-331` (nạp thanh ghi CONFIG + chuyển `control_state`), `sv:390-499` (instance `cmd_q`,
  đặc biệt `sv:446` `io_deq_ready`), `sv:500-512` (instance `cmd_tracker`),
  `sv:513-527` (sinh `io_dma_req`, đặc biệt `sv:514` `vaddr`, `sv:515-520` `laddr_*`, `sv:521` `dest`).
- Sơ đồ: đọc đầy đủ 122 dòng XML (`mxfile` 1 trang, 8 vertex nội dung + 8 edge + 12 cell legend/tiêu đề).

## Tên ↔ nội dung

Tiêu đề "Khối 1: Command Decode & Classify (Giải mã & Phân loại lệnh)" phản ánh đúng phạm vi nội
dung bên trong: tách trường lệnh, quyết định `DoConfig` (`sv:225`) và tính `dst_is_spad` (`sv:220`).
Tuy nhiên phần OUTPUT của sơ đồ mô tả chưa đủ tập hợp đích thật của hai tín hiệu này (thiếu
DMACommandTracker và đường hồi tiếp `io_deq_ready` về Input Queue), nên nội dung hiện hẹp hơn tên gọi.

## Findings (15)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng | Xử lý |
|---|-----|------|---------|--------|----------------|-------|
| 1 | Critical | rtl-fact | Edge `E6` (`source="P2" target="O_fsm2"`, nhãn `!DoConfig → alloc trigger`) | Sai khối nguồn. `!DoConfig` do hình thoi `D1` sinh (`sv:225`), không phải do `P2` (`dst_is_spad`, `sv:220`). RTL `sv:237`: `cmd_tracker_io_alloc_valid = ~(\|control_state) & _cmd_q_io_deq_valid & ~DoConfig` — hoàn toàn không phụ thuộc `dst_is_spad`. Vẽ như hiện tại tạo đường dữ liệu không tồn tại trong netlist. | Xóa `E6`, vẽ lại cạnh xuất phát từ `D1` (nhánh Sai), nhãn `cmd_tracker_io_alloc_valid = ~(\|control_state) & io_deq_valid & ~DoConfig (sv:237)`, `strokeColor=#10739e`. | **ĐÃ SỬA** — xác nhận lại `sv:220/237/514/521`: `dst_is_spad` chỉ xuất hiện ở `sv:514` và `sv:521`, không dính tới `alloc`. Đã xóa `E6`; thêm `E_d1_tracker` (`D1`→`O_tracker`, nhánh Sai, `#10739e`, fontColor `#a50e0e`) và `E_d1_fsm2` (`D1`→`O_fsm2`). |
| 2 | Critical | rtl-fact | Hộp `O_dmagen`, nhãn "dst_is_spad → chọn công thức vaddr/laddr (SPAD hay accumulator)" | Sai sự thật kỹ thuật hai chỗ: (a) `dst_is_spad` chỉ chọn công thức `io_dma_req_bits_vaddr` (`sv:514`) và lái trực tiếp `io_dma_req_bits_dest` (`sv:521`); KHÔNG có bit `laddr_*` nào phụ thuộc `dst_is_spad` (`sv:515-520` chỉ phụ thuộc `rs2`, `_GEN_9`, `pool_*`, `row_counter`, `block_counter`). (b) Nhánh còn lại không phải "accumulator": việc trỏ accumulator do `laddr.is_acc_addr = _GEN_9 \| rs2[31]` (`sv:515`) quyết định, độc lập với `dst_is_spad`. | Sửa nhãn thành: `dst_is_spad=1 → vaddr = rs1[31:0] + row_counter×rs1[63:32] (sv:514)`; `dst_is_spad=0 → vaddr = rs1[39:0] + (row_counter hoặc porow×pool_out_dim+pocol)×stride (sv:514)`; bỏ chữ "laddr" và "accumulator". Bổ sung một hộp cổng ngoài `io_dma_req_bits_dest` (màu cổng ngoài `#fff2cc/#d6b656`) do `dst_is_spad` lái thẳng (`sv:521`). | **ĐÃ SỬA** — đã đọc lại `sv:515-520`, không bit `laddr_*` nào có `dst_is_spad`. Nhãn `O_dmagen` viết lại đúng hai công thức `vaddr` (`sv:514`), bỏ "laddr"/"accumulator". Thêm hộp `O_dest` (`io_dma_req_bits_dest = dst_is_spad`, `sv:521`) màu cổng ngoài `#fff2cc/#d6b656` và cạnh `E_p2_dest`. |
| 3 | Critical | rtl-fact | Toàn sơ đồ — thiếu khối đích DMACommandTracker (Khối 5) | Đích quan trọng nhất của nhánh `!DoConfig` là `cmd_tracker.io_alloc_valid` (`sv:237`, nối vào instance tại `sv:503`). Sơ đồ không có hộp nào màu `#d5e8d4/#82b366`, nên đường `~DoConfig → alloc` bị mất; hộp `O_fsm2` (màu Khối 3) đang gánh nhầm mô tả "cấp phát tracker". | Thêm hộp OUTPUT `O_tracker` = "DMACommandTracker (Khối 5) — io_alloc_valid, io_alloc_bits_tag_rob_id", `fillColor=#d5e8d4; strokeColor=#82b366`; nối cạnh từ `D1` nhánh Sai, `strokeColor=#10739e`. Bỏ cụm "cấp phát tracker" khỏi `O_fsm2`. | **ĐÃ SỬA (SỬA-KHÁC ở nhãn)** — thêm `O_tracker` `#d5e8d4/#82b366` + `E_d1_tracker`, và đã bỏ "cấp phát tracker" khỏi `O_fsm2`. Khác đề xuất: KHÔNG ghi `io_alloc_bits_tag_rob_id` như tín hiệu do Khối 1 lái, vì `sv:505` cho thấy nó lấy từ `_cmd_q_io_deq_bits_rob_id_bits` (Khối 6); nhãn ghi rõ điều này. |
| 4 | Major | rtl-fact | Thiếu cạnh `D1 → O_dmagen` | `DoConfig` còn tham gia trực tiếp vào điều kiện phát yêu cầu DMA: `io_dma_req_valid_0 = ~(\|control_state) & _cmd_q_io_deq_valid & ~DoConfig & _cmd_tracker_io_alloc_ready \| …` (`sv:229`). Sơ đồ chỉ nối `dst_is_spad → O_dmagen`, thiếu hẳn đường `~DoConfig` sang Khối 4. | Thêm cạnh `D1` (nhánh Sai) → `O_dmagen`, nhãn `~DoConfig (thành phần điều kiện io_dma_req_valid, sv:229)`, `strokeColor=#10739e`. | **ĐÃ SỬA** — thêm `E_d1_dmagen` vào `O_dmagen` tại `entryY=0.3`, nhãn đỏ `#a50e0e`; cạnh `E_p2_dmagen` giữ nguyên vào `entryY=0.7` để hai nguồn không trùng điểm vào. |
| 5 | Major | rtl-fact | Thiếu đường hồi tiếp `DoConfig → cmd_q.io_deq_ready` (Khối 6) | `sv:446`: khi `control_state==2'b00` thì `io_deq_ready = _cmd_q_io_deq_valid & DoConfig`. Đây là tín hiệu do Khối 1 lái thẳng về Input Queue. Sơ đồ chỉ mô tả bằng lời trong `O_fsm1` ("dequeue ngay") mà không có hộp/cạnh, nên quy nhầm quyền lái `io_deq_ready` cho Control FSM. | Thêm hộp OUTPUT "Input Queue (cmd_q) — io_deq_ready", `fillColor=#dae8fc; strokeColor=#6c8ebf`; cạnh từ `D1` nhánh Đúng, `strokeColor=#10739e`, nhãn `io_deq_ready = io_deq_valid & DoConfig khi control_state==2'b00 (sv:446)`. | **ĐÃ SỬA** — xác nhận `sv:446` là toán tử ba ngôi theo `\|control_state`; nhánh `control_state==2'b00` đúng bằng `_cmd_q_io_deq_valid & DoConfig`. Thêm hộp `O_queue` `#dae8fc/#6c8ebf` + cạnh `E_d1_queue` (nhánh Đúng, `#2d7600`). |
| 6 | Major | rtl-fact | Hộp `O_cfg` ("DoConfig=1 → latch 12 thanh ghi từ rs1/rs2") | Số 12 thanh ghi ĐÚNG (`stride, activation, acc_scale, pool_stride, pool_size, pool_out_dim, pool_porows, pool_pocols, pool_orows, pool_ocols, pool_upad, pool_lpad`, `sv:309-331`) nhưng ĐIỀU KIỆN thiếu: RTL yêu cầu `~(\|control_state) & _cmd_q_io_deq_valid & DoConfig` (`sv:309, 315, 321, 326`), và `acc_scale` chỉ nạp khi thêm `rs2[63:32] != 32'hFFFFFFFF` (`sv:315`); nhóm `pool_*` còn bị gác bởi `rs1[5:4]`/`rs1[7:6]` (`sv:321, 326`). | Sửa nhãn thành `~(\|control_state) & io_deq_valid & DoConfig → latch 12 thanh ghi (sv:309-331)`, ghi chú ngoại lệ `acc_scale` (`rs2[63:32]≠0xFFFFFFFF`, `sv:315`) và điều kiện phụ của nhóm `pool_*`. | **ĐÃ SỬA (SỬA-KHÁC ở chi tiết)** — đếm lại đúng 12 thanh ghi (`sv:310-313` 4, `sv:316` 1, `sv:322-324` 3, `sv:327-330` 4). Ghi chính xác hơn đề xuất: `pool_stride`/`pool_size` (`sv:312-313`) KHÔNG bị gác thêm; chỉ `pool_out_dim/orows/ocols` cần `\|{rs1[5:4], rs1[7:6]}` (`sv:321`) và `pool_porows/pocols/upad/lpad` cần `\|rs1[5:4]` (`sv:326`). |
| 7 | Major | rtl-fact | Edge `E1` (`IN_cmd → P1`) — thiếu `io_deq_valid` | Hộp `IN_cmd` có liệt kê `io_deq_valid` nhưng không cạnh nào mang tín hiệu này sang khối xử lý, trong khi MỌI điều kiện đầu ra của Khối 1 đều AND với nó (`sv:229, 237, 309, 446`). Sơ đồ do đó thiếu một tín hiệu điều khiển bắt buộc. | Bổ sung `io_deq_valid` vào nhãn `E1` (hoặc vẽ cạnh riêng `IN_cmd → D1`), `strokeColor=#6c8ebf`. | **ĐÃ SỬA** — nhãn `E_in_p1` nay là `_cmd_q_io_deq_valid, funct[6:0], rs1[63:0]`, giữ `strokeColor=#6c8ebf` (nguồn Khối 6). |
| 8 | Minor | rtl-fact | Edge `E1` — thừa `rs2[63:0]` | Khối 1 không tiêu thụ `rs2`: `DoConfig` dùng `funct` + `rs1[1:0]` (`sv:225`), `dst_is_spad` chỉ dùng `funct` (`sv:220`). `rs2` là đầu vào của Khối 2 (`sv:310, 316`) và Khối 4 (`sv:515-520`). | Bỏ `rs2[63:0]` khỏi nhãn `E1`, hoặc tách thành cạnh riêng đi thẳng tới khối tiêu thụ (không qua `P1`). | **ĐÃ SỬA (SỬA-KHÁC)** — bỏ `rs2[63:0]` khỏi danh sách tín hiệu của `E_in_p1`, đồng thời thêm chú thích trên nhãn "rs2[63:0] không do Khối 1 tiêu thụ, đi thẳng tới Khối 2 và Khối 4" thay vì vẽ cạnh riêng (cạnh đó thuộc phạm vi sơ đồ Khối 2/4, vẽ ở đây sẽ trùng lặp). |
| 9 | Minor | rtl-fact | Edge `E5` (`D1 → P2`, "Sai: DoConfig=0") | Tạo phụ thuộc điều khiển không có trong netlist: `dst_is_spad` (`sv:220`) là wire tổ hợp thuần từ `funct`, tính song song với `DoConfig`, không nằm sau nhánh Sai. Hộp `P2` đã ghi chú "wire tính LUÔN LUÔN" nên hình tự mâu thuẫn với cạnh `E5`. | Đổi `E5` sang nét đứt (`dashed=1`) và ghi rõ "luồng điều khiển (khi nào kết quả có hiệu lực), không phải đường dữ liệu"; giữ `E_p1p2` là đường dữ liệu duy nhất tới `P2`. | **ĐÃ SỬA** — `E_d1_p2` nay có `dashed=1` và nhãn nêu rõ đây là quan hệ luồng điều khiển; bổ sung mục giải thích nét đứt vào `lg_note`. |
| 10 | Minor | rtl-fact | Hộp `P1` — chuỗi "config_cmd_type" | Tên `config_cmd_type` không tồn tại trong netlist `.sv`; netlist chỉ có biểu thức `_cmd_q_io_deq_bits_cmd_rs1[1:0] == 2'h2` (`sv:225`). Đây là tên trường của mô tả nguồn cấp cao, không phải tín hiệu RTL. | Đổi thành `rs1[1:0] (trường cmd_type của CONFIG)` để mọi định danh trên hình đều truy được về `StoreController.sv`. | **ĐÃ SỬA** — `grep config_cmd_type StoreController.sv` = 0 kết quả, xác nhận báo cáo đúng. Nhãn `P1` nay ghi `rs1[1:0] = _cmd_q_io_deq_bits_cmd_rs1[1:0] (trường cmd_type của lệnh CONFIG, sv:225)`. |
| 11 | Minor | rtl-fact | Hộp `O_fsm2` — "chuyển state (01 hoặc thẳng 10/11)" | Đúng về giá trị đích (`sv:308`: `control_state <= _last_row_T_30 ? {1'h1, \|pool_stride} : 2'h1`) nhưng thiếu điều kiện: chỉ chuyển khi `cmd_tracker_io_alloc_valid & _cmd_tracker_io_alloc_ready` (`sv:305`), và nhánh "thẳng 10/11" đòi `_last_row_T_30 = io_dma_req_ready & io_dma_req_valid_0` (`sv:238`), bit thấp `= \|pool_stride`. | Ghi rõ: `alloc fire → nếu io_dma_req cũng fire cùng chu kỳ thì vào {1'b1, \|pool_stride} (10/11), ngược lại vào 01 (sv:305-308, sv:238)`. | **ĐÃ SỬA** — nhãn `O_fsm2` viết lại đầy đủ điều kiện `~DoConfig` + `alloc_valid & alloc_ready` (`sv:305`) và định nghĩa `_last_row_T_30` (`sv:238`). Dùng ký hiệu `:=` thay `<=` để tránh ký tự `<` trong thuộc tính XML. |
| 12 | Minor | xml | Hộp `IN_cmd` — tên tín hiệu rút gọn | Hình ghi `io_deq_valid`, `io_deq_bits_cmd_inst_funct[6:0]`, `io_deq_bits_cmd_rs1[63:0]`, `io_deq_bits_cmd_rs2[63:0]` — đây là tên cổng của instance `cmd_q` (`sv:447-457`); tên wire trong `StoreController.sv` là `_cmd_q_io_deq_valid`, `_cmd_q_io_deq_bits_*` (`sv:185-189`). Không sai nhưng dễ nhầm khi tra chéo. | Ghi dạng đầy đủ `_cmd_q_io_deq_bits_cmd_inst_funct[6:0]` … hoặc thêm chú thích "tiền tố `_cmd_q_` được lược bỏ (sv:185-189)". | **ĐÃ SỬA** — `IN_cmd` dùng tên wire đầy đủ có tiền tố `_cmd_q_`, kèm chú thích neo `sv:185-189` và `sv:447-457`. |
| 13 | Minor | xml | Nhãn `E2` ("funct, rs1[1:0]") và hình thoi `D1` ("funct==0") | Thiếu chú thích độ rộng bit / định dạng hằng: RTL là `funct[6:0] == 7'h0` (`sv:225`). Các phần tử khác trên hình đã ghi `[6:0]`, `2'b10` nên không nhất quán. | Sửa `E2` → `funct[6:0], rs1[1:0]`; `D1` → `funct[6:0]==7'h0 && rs1[1:0]==2'b10`. | **ĐÃ SỬA** — `E_p1_d1` = `funct[6:0], rs1[1:0]`; `D1` = `funct[6:0]==7'h0 && rs1[1:0]==2'b10` (`2'h2` ≡ `2'b10`). |
| 14 | Minor | xml | id các cạnh `E1`, `E2`, `E3`, `E4`, `E5`, `E6`, `E7` | id không mang nghĩa (chỉ `E_p1p2` đặt đúng quy ước), gây khó khi tham chiếu trong báo cáo và khi sửa hàng loạt. | Đổi thành `E_in_p1`, `E_p1_d1`, `E_d1_cfg`, `E_d1_fsm1`, `E_d1_p2`, `E_d1_tracker`, `E_p2_dmagen`. | **ĐÃ SỬA** — id mới: `E_in_p1`, `E_p1_d1`, `E_p1p2`, `E_d1_queue`, `E_d1_cfg`, `E_d1_fsm1`, `E_d1_fsm2`, `E_d1_tracker`, `E_d1_dmagen`, `E_d1_p2`, `E_p2_dmagen`, `E_p2_dest` (12 cạnh, đặt tên theo `nguồn_đích`). |
| 15 | Minor | color-block | Cell `hdr_proc` | Dải tiêu đề cột giữa được tô `#b1ddf0/#10739e` trong khi `hdr_in`/`hdr_out` không tô nền — bất đối xứng về thẩm mỹ, và một dải tiêu đề tô màu khối dễ bị đọc nhầm là một hộp xử lý. | Bỏ `fillColor/strokeColor` của `hdr_proc` cho đồng bộ với `hdr_in`/`hdr_out`, hoặc tô nền cả ba dải theo màu khối tương ứng. | **ĐÃ SỬA** — chọn phương án bỏ `fillColor/strokeColor` của `hdr_proc` (quy ước 3 dành màu khối cho hộp xử lý và hình thoi, không dành cho dải tiêu đề). |

## Các mục đã kiểm và ĐẠT

- **Màu khối (B):** toàn bộ 8 hộp nội dung đúng bảng màu — `IN_cmd` `#dae8fc/#6c8ebf` (nguồn = Khối 6);
  `P1`, `D1`, `P2` `#b1ddf0/#10739e` (khối đang vẽ); `O_cfg` `#cdeb8b/#36393d` (đích = Khối 2);
  `O_fsm1`, `O_fsm2` `#ffe6cc/#d79b00` (đích = Khối 3); `O_dmagen` `#e1d5e7/#9673a6` (đích = Khối 4).
  5 ô legend khớp màu tương ứng. Không có lỗi tô màu hộp xử lý.
- **Màu bus (C):** cả 8 edge đều lấy `strokeColor` của khối NGUỒN — `E1` `#6c8ebf` (nguồn Khối 6);
  `E2`, `E_p1p2`, `E3`, `E4`, `E5`, `E6`, `E7` `#10739e` (nguồn Khối 1). Không có edge sai màu.
- **Toàn vẹn XML (D):** 8/8 edge có `source=`/`target=` trỏ tới id có thật (`IN_cmd`, `P1`, `D1`, `P2`,
  `O_cfg`, `O_fsm1`, `O_fsm2`, `O_dmagen`); không có id mồ côi; 28/28 cell có chữ đều dùng
  `fontFamily=Helvetica`; các thực thể `&amp;`/`&nbsp;` được escape hai lần nhưng render đúng
  ("&", khoảng trắng) do `html=1`.
- **Quy ước trích dẫn (E):** ĐẠT — không xuất hiện bất kỳ chuỗi `.scala` nào trong file (`grep "scala"` = 0 kết quả);
  không có "StoreController.scala", "DMACommandTracker.scala", "Decoupled.scala".
- **Sự kiện RTL đã xác nhận đúng trên hình:** `DoConfig = funct==7'h0 & rs1[1:0]==2'h2` (`sv:225`) khớp nhãn `D1`;
  `dst_is_spad = funct == 7'h17` (`sv:220`) khớp nhãn `P2`; số "12 thanh ghi" của Config cache khớp `sv:191-204`
  và `sv:309-331`; `O_fsm1` ("DoConfig=1 → dequeue ngay, giữ state IDLE") khớp `sv:305, 446`.

## Kết luận

Sơ đồ đúng về **màu khối**, **màu bus** và **toàn vẹn XML**, và không vi phạm quy ước trích dẫn `.scala`.
Sai sót tập trung ở nhóm A (đối chiếu RTL): tổng **15 finding** — **3 Critical**, **4 Major**, **8 Minor**.
Ba lỗi Critical đều liên quan đến bản đồ tiêu thụ tín hiệu ở phía đầu ra: cạnh `E6` gán nhầm `!DoConfig`
cho khối `P2`, nhãn `O_dmagen` gán sai ảnh hưởng của `dst_is_spad` lên `laddr`, và thiếu hoàn toàn khối
đích DMACommandTracker (Khối 5). Cần sửa các finding Critical/Major trước khi chèn hình vào báo cáo;
KHÔNG chỉnh sửa file `.drawio` trong bước audit này.

## Lần sửa 1 — 2026-08-04

**Phạm vi:** `document/StoreController/sodokhoi_1_command_decode_classify.drawio` (ghi đè toàn file).

**Bước xác nhận lại RTL trước khi sửa.** Đã mở lại `StoreController.sv` tại đúng các dòng mà báo cáo
viện dẫn (`sv:220`, `sv:225`, `sv:229`, `sv:237`, `sv:305-331`, `sv:446`, `sv:500-512`, `sv:513-527`) và
chạy `grep -n "config_cmd_type\|dst_is_spad\|DoConfig"`. Kết quả: `dst_is_spad` chỉ được tham chiếu ở
`sv:514` (chọn công thức `vaddr`) và `sv:521` (`io_dma_req_bits_dest`); `DoConfig` được tham chiếu ở
`sv:229`, `sv:237`, `sv:305`, `sv:309`, `sv:315`, `sv:321`, `sv:326`, `sv:446`; chuỗi `config_cmd_type`
không tồn tại. Toàn bộ 15 finding đều được RTL xác nhận.

**Thống kê xử lý:** 15/15 finding **ĐÃ SỬA** (3 Critical + 4 Major + 8 Minor).
**BÁC BỎ: 0.** **BỎ QUA: 0.**
Trong đó 3 finding được áp dụng theo phương án khác với đề xuất của báo cáo (đánh dấu *SỬA-KHÁC*):

- **#3** — không gán `io_alloc_bits_tag_rob_id` cho Khối 1: `sv:505` cho thấy cổng này nối tới
  `_cmd_q_io_deq_bits_rob_id_bits`, tức do Khối 6 lái. Nhãn `O_tracker` ghi rõ Khối 1 chỉ lái
  `cmd_tracker_io_alloc_valid` (`sv:237` → cổng `io_alloc_valid` `sv:503`).
- **#6** — mô tả điều kiện nạp thanh ghi chi tiết hơn đề xuất: `pool_stride`/`pool_size` (`sv:312-313`)
  nằm trong khối `sv:309` nên KHÔNG bị gác thêm; chỉ `pool_out_dim/orows/ocols` cần `|{rs1[5:4], rs1[7:6]}`
  (`sv:321`) và `pool_porows/pocols/upad/lpad` cần `|rs1[5:4]` (`sv:326`).
- **#8** — giữ `rs2[63:0]` dưới dạng chú thích phủ định trên nhãn `E_in_p1` thay vì vẽ cạnh riêng, vì
  cạnh `rs2 → Khối 2 / Khối 4` thuộc phạm vi sơ đồ của các khối đó.

**Thay đổi cấu trúc sơ đồ:**

- Thêm 3 hộp OUTPUT: `O_queue` (Khối 6, `#dae8fc/#6c8ebf`, `io_deq_ready`, `sv:446`),
  `O_tracker` (Khối 5, `#d5e8d4/#82b366`, `sv:237`/`sv:503`),
  `O_dest` (cổng ra ngoài module, `#fff2cc/#d6b656`, `io_dma_req_bits_dest`, `sv:521`).
- Xóa cạnh sai `E6` (`P2 → O_fsm2`); `D1` nay có 6 cạnh ra (`O_queue`, `O_cfg`, `O_fsm1`, `O_fsm2`,
  `O_tracker`, `O_dmagen`) và `P2` có 2 cạnh ra (`O_dmagen`, `O_dest`).
- Bố trí lại quạt tín hiệu từ `D1`: điểm rẽ dọc giảm dần theo `x` (1290 → 1250 → 1210 → 1170 → 1130)
  khi đích nằm càng thấp, nên **không có cạnh nào cắt nhau**; hai trục của `P2` đặt tại `x=1090` và
  `x=1050` nằm hoàn toàn bên trái các trục của `D1`.
- Thêm 2 mục legend (Khối 5 `#d5e8d4/#82b366`, cổng ngoài `#fff2cc/#d6b656`) và giải thích nét đứt.
- Chiều cao trang tăng `720 → 1020` để chứa 7 hộp OUTPUT và legend mở rộng.
- Giữ nguyên toàn bộ quy ước bất biến: màu khối, màu cạnh = màu khối nguồn, nhánh Đúng `#2d7600` /
  nhánh Sai `#a50e0e`, `fontFamily=Helvetica` ở mọi cell, mọi trích dẫn dạng `sv:DÒNG`.

**Kết quả kiểm tra sau khi sửa:**

- `cells: 46` · `dup: []` · `missing: []`
- `grep -c scala sodokhoi_1_command_decode_classify.drawio` = `0`
- Bổ sung: không cell nào có chữ mà thiếu `fontFamily=Helvetica` (danh sách rỗng).
