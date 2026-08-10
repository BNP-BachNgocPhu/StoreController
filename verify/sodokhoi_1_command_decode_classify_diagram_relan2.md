# Tái kiểm lần 2: sodokhoi_1_command_decode_classify.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:** `document/StoreController/StoreController.sv` — đọc lại trực tiếp các dòng:
`sv:183-192` (khai báo wire `_cmd_q_io_deq_*`, `_cmd_tracker_io_alloc_ready`), `sv:209` (`mvout_1d_enabled`),
`sv:220` (`dst_is_spad = funct == 7'h17`), `sv:225` (`DoConfig`), `sv:229` (`io_dma_req_valid_0`),
`sv:230` (`_io_dma_req_bits_vaddr_T`), `sv:237` (`cmd_tracker_io_alloc_valid`), `sv:238` (`_last_row_T_30`),
`sv:300-335` (chuyển `control_state` và nạp 12 thanh ghi CONFIG), `sv:440-460` (instance `cmd_q`, `sv:446`
`io_deq_ready`), `sv:500-512` (instance `cmd_tracker`, `sv:503`, `sv:505`, `sv:506`),
`sv:513-532` (sinh `io_dma_req`, `sv:514` `vaddr`, `sv:515-520` `laddr_*`, `sv:521` `dest`).
Đối chiếu chéo: `sodokhoi_4_dma_request_gen.drawio`, `sodokhoi_6_input_queue.drawio` (tiền lệ quy ước màu).
Sơ đồ: đọc đủ 189 dòng XML (46 `mxCell`, 32 vertex, 12 edge).

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | **ĐÚNG** | `E6` (`P2→O_fsm2`) đã bị xóa hoàn toàn (không còn id `E6` trong file). Hai cạnh mới `E_d1_tracker` và `E_d1_fsm2` đều xuất phát từ `D1`, `strokeColor=#10739e`, nhãn nhánh Sai `#a50e0e`. Nhãn `O_tracker` chép đúng `sv:237`. |
| 2 | Critical | **ĐÚNG** | `grep` xác nhận không còn chuỗi `laddr`/`accumulator` trong file. Hai công thức `vaddr` trong `O_dmagen` khớp `sv:514` (`{8'h0, rs1[31:0]} + _GEN_7*{8'h0, rs1[63:32]}` với `_GEN_7={28'h0,row_counter}`; nhánh còn lại `rs1[39:0] + …*stride`). Đã thêm hộp cổng ra `O_dest` (`sv:521`). Xem M2 về màu và m4 về tín hiệu chọn nhánh. |
| 3 | Critical | **ĐÚNG** | `O_tracker` `#d5e8d4/#82b366` đã có; `O_fsm2` không còn cụm "cấp phát tracker". Cách sửa-khác về `io_alloc_bits_tag_rob_id` được RTL ủng hộ: `sv:505` nối cổng này tới `_cmd_q_io_deq_bits_rob_id_bits[5:0]` (`sv:189`), tức Khối 6 lái — báo cáo sửa đúng, đề xuất gốc sai. |
| 4 | Major | **ĐÚNG** | `E_d1_dmagen` vào `entryY=0.3`, nhãn trích `sv:229` khớp nguyên văn `~(\|control_state) & _cmd_q_io_deq_valid & ~DoConfig & _cmd_tracker_io_alloc_ready \| …`. `E_p2_dmagen` chuyển sang `entryY=0.7`, hai nguồn không trùng điểm vào. |
| 5 | Major | **ĐÚNG** | `sv:446` là ternary theo `(\|control_state)`; nhánh `control_state==2'b00` đúng bằng `_cmd_q_io_deq_valid & DoConfig`. Hộp `O_queue` `#dae8fc/#6c8ebf` (màu khối đích) + `E_d1_queue` nhánh Đúng `#2d7600`. |
| 6 | Major | **CHƯA ĐẠT (một phần)** | Điều kiện chung `~(\|control_state) & _cmd_q_io_deq_valid & DoConfig` và ngoại lệ `acc_scale` (`sv:315`) ghi đúng. Nhưng dòng "Nhóm `pool_*`: cần thêm …" **sai với `pool_stride`/`pool_size`** (`sv:312-313`) — hai thanh ghi này nằm trong khối `sv:309`, KHÔNG bị gác thêm. Báo cáo tự nhận "nhãn tách đúng `sv:321` vs `sv:326`" nhưng nhãn thực tế trong `.drawio` không tách. Xem M1. |
| 7 | Major | **ĐÚNG** | `E_in_p1` nay mang `_cmd_q_io_deq_valid, funct[6:0], rs1[63:0]`, giữ `strokeColor=#6c8ebf` (màu khối nguồn — Khối 6). |
| 8 | Minor | **ĐÚNG** | `rs2[63:0]` đã rời danh sách tín hiệu của `E_in_p1`. Xem m5 (mâu thuẫn nhẹ với hộp `IN_cmd`). |
| 9 | Minor | **ĐÚNG** | `E_d1_p2` có `dashed=1`, nhãn nêu rõ là quan hệ luồng điều khiển; `lg_note` đã giải thích nét đứt. |
| 10 | Minor | **ĐÚNG** | `grep config_cmd_type` = 0 trong cả `.sv` lẫn `.drawio`. Xem m3 về `CONFIG_STORE`. |
| 11 | Minor | **ĐÚNG** | `O_fsm2` khớp `sv:305` (`~io_deq_valid \| DoConfig \| ~(alloc_valid & alloc_ready)` → no-op) và `sv:308` (`_last_row_T_30 ? {1'h1,\|pool_stride} : 2'h1`), `sv:238` đúng. Ký hiệu `1'b1` thay `1'h1` là tương đương. |
| 12 | Minor | **ĐÚNG** | `IN_cmd` dùng tên wire đầy đủ `_cmd_q_*`, neo `sv:185-189` và `sv:447-457` đều kiểm chứng đúng. |
| 13 | Minor | **ĐÚNG** | `D1` = `funct[6:0]==7'h0 && rs1[1:0]==2'b10` ≡ `sv:225` (`2'h2`). |
| 14 | Minor | **ĐÚNG (còn 1 ngoại lệ)** | 12/12 cạnh đã đặt tên có nghĩa, nhưng `E_p1p2` không theo đúng quy ước `E_<nguồn>_<đích>` mà chính báo cáo tuyên bố (phải là `E_p1_p2`). Xem m6. |
| 15 | Minor | **ĐÚNG** | `hdr_proc` không còn `fillColor`/`strokeColor`, đồng bộ với `hdr_in`/`hdr_out`. |

**Tổng:** 14/15 xử lý đúng; 1 (#6) chỉ đạt một phần. Không có finding nào bị bác bỏ sai.

## Finding MỚI (2 Major + 4 Minor)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|---|---|---|---|---|
| M1 | Major | rtl-fact | Hộp `O_cfg`, dòng 3 của nhãn | "Nhóm `pool_*`: cần thêm `\|{rs1[5:4], rs1[7:6]}` (sv:321) hoặc `\|rs1[5:4]` (sv:326)" — phát biểu SAI cho `pool_stride` (`sv:312`) và `pool_size` (`sv:313`): hai thanh ghi này được nạp ngay trong khối `sv:309`, không có điều kiện gác nào thêm. Đọc theo nhãn hiện tại, người đọc sẽ kết luận `pool_stride` chỉ được nạp khi `\|rs1[5:4]` — tức tự tham chiếu chính giá trị sắp ghi, một điều kiện không tồn tại trong netlist. | Ghi rõ 3 nhóm: (a) `sv:309-313` — `stride, activation, pool_stride, pool_size`, không gác thêm; (b) `sv:315-316` — `acc_scale`, thêm `rs2[63:32] != 32'hFFFFFFFF`; (c) `sv:321-324` — `pool_out_dim, pool_orows, pool_ocols`, thêm `\|{rs1[5:4], rs1[7:6]}`; (d) `sv:326-330` — `pool_porows, pool_pocols, pool_upad, pool_lpad`, thêm `\|rs1[5:4]`. |
| M2 | Major | color-block | Hộp `O_dest` (`#fff2cc/#d6b656`) + ô legend `lg_sw_port`/`lg_lb_port` | `io_dma_req_bits_dest` là **cổng RA** ngoài module do **một mình Khối 1 lái** (`sv:521` ← `dst_is_spad`, `sv:220`). Theo quy ước 2 ("cổng ra ngoài do MỘT khối lái thì tô màu khối đó") thì phải là màu Khối 1. Tiền lệ trong cùng bộ tài liệu khẳng định điều này: `sodokhoi_6` hộp `OUT_ready` ghi thẳng "Nguồn lái duy nhất là Khối 6 ⇒ tô màu Khối 6" (`#dae8fc`), `OUT_busy` mới tô xám `#bac8d3` vì có 2 nguồn; `sodokhoi_4` hộp `OUT_dma_main` tô `#e1d5e7`. Màu vàng `#fff2cc` trong bộ này chỉ dùng cho **cổng VÀO** ngoài module (`sodokhoi_4:IN_ext`, `sodokhoi_6:IN_cmd/IN_clk`). Việc tô vàng khiến `O_dest` đọc như một cổng vào/vô chủ. | Đổi `O_dest` sang `fillColor=#b1ddf0;strokeColor=#10739e`; sửa mục legend thành "cổng ra NGOÀI module do một khối lái → tô màu khối lái" hoặc bỏ hẳn ô vàng (sau khi đổi, sơ đồ không còn phần tử vàng nào). Ghi chú: hàng bảng bất biến "cổng vào/ra ngoài do 1 khối lái → #fff2cc" mâu thuẫn với quy ước 2; đề nghị chốt theo quy ước 2 + tiền lệ `sodokhoi_6` để toàn bộ 6 sơ đồ nhất quán. |
| m3 | Minor | naming | `subtitle` và hộp `D1` — chuỗi `CONFIG_STORE` (2 chỗ) | Định danh `CONFIG_STORE` không tồn tại trong `StoreController.sv` (`grep` = 0). Đây đúng tiêu chí đã dùng để loại `config_cmd_type` ở finding #10 lần 1; chuỗi này cũng không xuất hiện ở 5 sơ đồ còn lại của bộ. | Thay bằng mô tả truy được về netlist: "`rs1[1:0] == 2'b10` — cmd_type của lệnh CONFIG cho đường mvout (sv:225)". |
| m4 | Minor | rtl-fact | Hộp `O_dmagen`, dòng `dst_is_spad=0` | Nhãn ghi "(porow_counter × pool_out_dim + pocol_counter, **hoặc** row_counter)" mà không nêu tín hiệu chọn giữa hai công thức: `_io_dma_req_bits_vaddr_T = (\|pool_stride) \| mvout_1d_enabled` (`sv:230`, dùng tại `sv:514`). Người đọc không biết cái gì quyết định nhánh. `sodokhoi_4` (hộp `D1`) đã nêu đúng tín hiệu này ⇒ hai sơ đồ lệch mức chi tiết. | Bổ sung: "`_io_dma_req_bits_vaddr_T = (\|pool_stride) \| mvout_1d_enabled` (sv:230) chọn giữa nhánh pooling và nhánh tuyến tính". |
| m5 | Minor | xml/nhãn | Hộp `IN_cmd` vs nhãn `E_in_p1` | `IN_cmd` vẫn liệt kê `_cmd_q_io_deq_bits_cmd_rs2[63:0]` như tín hiệu vào của cột INPUT, trong khi nhãn `E_in_p1` khẳng định "rs2[63:0] không do Khối 1 tiêu thụ" ⇒ mâu thuẫn nội tại nhẹ trong cùng một hình. | Thêm hậu tố "(không dùng trong Khối 1 — liệt kê để đối chiếu `sv:188`)" ngay sau dòng `rs2` trong `IN_cmd`. |
| m6 | Minor | xml | id `E_p1p2` | Không theo quy ước `E_<nguồn>_<đích>` mà lần sửa 1 tuyên bố áp dụng cho toàn bộ 12 cạnh (11 cạnh còn lại đều có gạch dưới phân tách). | Đổi id thành `E_p1_p2`. |

**Nit (không tính vào tổng):** (a) 5/6 điểm xuất phát cạnh từ `D1` đặt `exitX=1` với `exitY` = 0.15/0.35/0.65/0.85/1.0 rơi **ngoài** biên hình thoi (`|x−800|/110 + |y−205|/60 > 1`; chỉ `exitY=0.5` trùng đỉnh phải), nên khi render 5 mũi tên sẽ bắt đầu ở khoảng trắng, tách rời hình thoi — nặng nhất là `E_d1_dmagen` (`exitY=1`, rơi đúng góc dưới-phải của bounding box). Nên cho cả 6 cạnh xuất phát từ `exitX=1;exitY=0.5` rồi tách bằng waypoint, hoặc bỏ `exitX/exitY` để dùng floating connection. (b) Nhãn `E_d1_dmagen` (nền trắng, y≈265, trải x≈982-1202) cắt ngang đoạn dọc `x=1170` của `E_d1_tracker`, sẽ che một mẩu đường; nới nhãn sang `x=-0.7` là hết.

## Kiểm tra chồng lấn hộp

Đã so sánh tổ hợp mọi cặp trong 32 vertex (`x, y, width, height`):

```
overlaps: []
```

**Không có cặp nào chồng lấn.** Ba hộp mới nằm gọn trong các khe trống của cột OUTPUT: `O_queue` y 135-191, `O_cfg` 205-289, `O_fsm1` 295-353, `O_fsm2` 362-454, `O_tracker` 464-534, `O_dmagen` 544-644, `O_dest` 654-710 — khoảng cách tối thiểu giữa hai hộp liền kề là 6 px (`O_fsm1`↔`O_fsm2`), không âm. Legend bắt đầu tại y=740, kết thúc y=992, nằm trong `pageHeight=1020`. Không cạnh nào cắt nhau (đã dựng lại toàn bộ 12 đường orthogonal từ waypoint: trục dọc của `D1` giảm dần 1290→1130 theo độ sâu đích, hai trục của `P2` ở 1090 và 1050 nằm bên trái toàn bộ trục của `D1`).

## Kiểm tra bắt buộc

```
cells: 46 dup: [] missing: []
grep -c scala sodokhoi_1_command_decode_classify.drawio = 0
no-helvetica: []            (44/44 cell có style đều mang fontFamily=Helvetica)
```

- **(B) Màu khối:** 16 hộp/hình thoi nội dung — `IN_cmd` `#dae8fc/#6c8ebf` (nguồn Khối 6) ✔; `P1/D1/P2` `#b1ddf0/#10739e` ✔; `O_queue` `#dae8fc/#6c8ebf` ✔; `O_cfg` `#cdeb8b/#36393d` ✔; `O_fsm1/O_fsm2` `#ffe6cc/#d79b00` ✔; `O_tracker` `#d5e8d4/#82b366` ✔; `O_dmagen` `#e1d5e7/#9673a6` ✔; `O_dest` — **xem M2**. 7 ô legend khớp 7 màu đang dùng.
- **(C) Màu bus:** 12/12 cạnh lấy `strokeColor` của khối NGUỒN — `E_in_p1` `#6c8ebf` (Khối 6), 11 cạnh còn lại `#10739e` (Khối 1) ✔. Nhánh Đúng `#2d7600` (3 cạnh: `queue`, `cfg`, `fsm1`), nhánh Sai `#a50e0e` (4 cạnh: `fsm2`, `tracker`, `dmagen`, `p2`) ✔; 5 cạnh dữ liệu không gán fontColor ✔.
- **(D) Toàn vẹn XML & nhãn:** không id trùng, không `source`/`target` mồ côi, mọi trích dẫn dạng `sv:DÒNG`, độ rộng bit ghi đủ ở `funct[6:0]`, `rs1[63:0]`, `rs2[63:0]`, `rob_id[5:0]`, `row_counter[11:0]`.
- **(E) Vi phạm ".scala":** không có (0 kết quả).

## Kết luận

**Còn 0 Critical + 2 Major** (M1 — nhãn `O_cfg` phát biểu sai điều kiện nạp `pool_stride`/`pool_size`, là phần tồn dư của finding #6 lần 1; M2 — `O_dest` tô màu cổng vào `#fff2cc` thay vì màu khối lái, lệch quy ước 2 và lệch tiền lệ `sodokhoi_4`/`sodokhoi_6`) **+ 4 Minor** (m3-m6) **+ 2 nit bố cục**.
Ba lỗi Critical lần 1 đã được xử lý đúng và có bằng chứng RTL; không phát sinh lỗi cấu trúc mới: không hộp nào chồng lấn, không cạnh nào sai màu nguồn, không cell nào mất `fontFamily`, không vi phạm quy ước `.scala`.

## Lần sửa 3 (hoàn thiện) — 2026-08-04

**RTL đã đọc lại trực tiếp để xác minh trước khi sửa:** `StoreController.sv` các dòng 185-189, 209, 220, 225, 229, 230, 237, 238, 300-331, 446, 447-457, 503, 505, 514, 521, 528-532.

### A. Áp quy ước màu bản chốt (R1-R9)

| Phần tử | Trước | Sau | Căn cứ |
|---|---|---|---|
| `O_dest` (`io_dma_req_bits_dest`) | `#fff2cc/#d6b656` (vàng) | `#b1ddf0/#10739e` (Khối 1) | **R3** — `sv:521` `assign io_dma_req_bits_dest = dst_is_spad;`, mà `dst_is_spad` chỉ do Khối 1 lái (`sv:220`). Đúng MỘT khối lái ⇒ tô màu khối đó. Vàng không bao giờ dùng cho cổng ra. |
| Ô legend `lg_sw_port`/`lg_lb_port` (ô vàng) | có | **đã gỡ bỏ** | Sau khi đổi `O_dest`, sơ đồ không còn phần tử vàng nào. `grep -i fff2cc` = 0. Nội dung quy ước R3 được chuyển vào `lg_note`. |

Rà soát toàn bộ: 6 màu khối đang dùng đều khớp R1 (`#dae8fc` Khối 6 — `IN_cmd`, `O_queue`; `#b1ddf0` Khối 1 — `P1`, `D1`, `B_true`, `B_false`, `P2`, `O_dest`; `#cdeb8b` Khối 2 — `O_cfg`; `#ffe6cc` Khối 3 — `O_fsm1`, `O_fsm2`; `#d5e8d4` Khối 5 — `O_tracker`; `#e1d5e7` Khối 4 — `O_dmagen`). R4/R5/R6 đạt. **R7**: kịch bản đối chiếu `strokeColor` của từng cạnh với `strokeColor` của hộp nguồn cho kết quả **0 sai lệch** (14/14 cạnh). **R8**: `E_d1_btrue` `#2d7600`, `E_d1_bfalse` `#a50e0e`. R2 và R9 không phát sinh trong sơ đồ này (không có cổng vào ngoài module, không có hộp ghi chú phụ).

### B. Xử lý finding vòng 2

| # | Kết quả | Chi tiết |
|---|---|---|
| **M1** | **ĐÃ SỬA** | Nhãn `O_cfg` viết lại thành bốn nhóm truy được về netlist: điều kiện chung `~(\|control_state) & _cmd_q_io_deq_valid & DoConfig`; **(a) sv:309-313** `stride, activation, pool_stride, pool_size` — KHÔNG có điều kiện gác bổ sung; **(b) sv:315-316** `acc_scale` — thêm `rs2[63:32] != 32'hFFFFFFFF`; **(c) sv:321-324** `pool_out_dim, pool_orows, pool_ocols` — thêm `\|{rs1[5:4], rs1[7:6]}`; **(d) sv:326-330** `pool_porows, pool_pocols, pool_upad, pool_lpad` — thêm `\|rs1[5:4]`. Đây cũng là phần tồn dư của finding #6 lần 1, nay khép lại. Tổng 4+1+3+4 = 12 thanh ghi, khớp phát biểu "nạp 12 thanh ghi cấu hình". |
| **M2** | **ĐÃ SỬA** | Xem mục A. |
| **m3** | **ĐÃ SỬA** | `CONFIG_STORE` bị loại khỏi `subtitle` và `D1`. `subtitle` nay ghi `DoConfig = (funct[6:0]==7'h0 && rs1[1:0]==2'b10), sv:225`; `D1` rút gọn còn `DoConfig ? / funct[6:0] == 7'h0 && / rs1[1:0] == 2'b10 / (sv:225)`; ghi chú ngữ nghĩa `rs1[1:0]` chuyển sang `P1`: "(rs1[1:0] là trường cmd_type của lệnh CONFIG — sv:225)". `grep -c CONFIG_STORE` = 0. |
| **m4** | **ĐÃ SỬA** | `O_dmagen` thêm dòng: "Chọn giữa hai công thức của nhánh dst_is_spad=0: `_io_dma_req_bits_vaddr_T = (\|pool_stride) \| mvout_1d_enabled` (sv:230, dùng tại sv:514)". Xác minh: `sv:230` định nghĩa wire này, `sv:514` dùng nó làm điều kiện ternary thứ hai. |
| **m5** | **ĐÃ SỬA** | Dòng `rs2` trong `IN_cmd` nay ghi "`_cmd_q_io_deq_bits_cmd_rs2[63:0]` — không dùng trong Khối 1, liệt kê để đối chiếu sv:188". Nhãn `E_in_p1` rút về danh sách tín hiệu thuần (`_cmd_q_io_deq_valid`, `funct[6:0]`, `rs1[63:0]`), không còn phát biểu đối lập. |
| **m6** | **ĐÃ SỬA (khác cách)** | Cạnh `E_p1p2` đổi thành `E_p1_p2`. Nhân dịp tái cấu trúc, toàn bộ 14 cạnh được đặt lại theo quy ước `E_<nguồn>_<đích>`: `E_in_p1, E_p1_d1, E_p1_p2, E_d1_btrue, E_d1_bfalse, E_bfalse_p2, E_btrue_queue, E_btrue_cfg, E_btrue_fsm1, E_bfalse_fsm2, E_bfalse_tracker, E_bfalse_dmagen, E_p2_dmagen, E_p2_dest`. |
| **nit (a)** | **ĐÃ SỬA (theo G2)** | Hình thoi `D1` trước đây có 7 cạnh, 5 trong đó neo `exitX=1` với `exitY` rơi ngoài biên hình thoi. Nay `D1` chỉ còn **3 cạnh**, dùng đúng ba điểm giữa cạnh hợp lệ: vào `(0,0.5)`, ra `(1,0.5)` và ra `(0.5,1)`. Hai hộp trung gian **`B_true`** ("Nhánh Đúng — DoConfig = 1") và **`B_false`** ("Nhánh Sai — DoConfig = 0") gom tín hiệu rồi phân phối tới sáu đích. Kịch bản kiểm G2 báo 0 vi phạm. |
| **nit (b)** | **ĐÃ SỬA** | Bố cục định tuyến làm lại hoàn toàn; nhãn được đặt trên các đoạn ngang trong hành lang trống `x = 1010…1520` (xem mục C). |

**Không có finding nào bị bác bỏ** — cả sáu finding vòng 2 đều được RTL xác nhận là đúng khi đọc lại `sv:220`, `sv:225`, `sv:230`, `sv:309-330`, `sv:514`, `sv:521`.

### C. Dọn hình học

- **Tái cấu trúc luồng:** `P1 → D1 → {B_true, B_false} → 6 đích`; `P2` nhận `funct[6:0]` từ `P1` (đường dữ liệu) và một cạnh nét đứt điều khiển từ `B_false`. Nhờ vậy mọi hình thoi đều ≤ 4 cạnh và mọi cạnh đều xuất/nhập tại điểm giữa cạnh hợp lệ.
- **Khổ trang:** `pageWidth` 1700 → **1900** để mở rộng hành lang định tuyến `x = 1010…1520`, đủ chỗ đặt nhãn cạnh dài mà không phủ trắng lên hộp.
- **Hành lang dọc tách bạch:** `x = 1300 / 1340 / 1380` cho ba cạnh từ `B_true`; `x = 1240 / 1160 / 1080` cho ba cạnh từ `B_false`; `x = 1050 / 1030` cho hai cạnh từ `P2`. Đối chiếu vét cạn từng đoạn: **0 giao cắt cạnh-cạnh** và **0 va chạm cạnh-hộp**.
- **Va chạm đã khử:** 5 neo hình thoi lơ lửng (nit a) + 1 nhãn cạnh phủ lên đường dẫn (nit b) + 0 chồng lấn hộp (vốn đã sạch) ⇒ **6 lỗi hình học**.
- **G3:** mọi hộp được nới chiều cao theo ước lượng số dòng (`O_cfg` 84 → 164; `O_dmagen` 100 → 176; `O_fsm2` 92 → 108; `O_tracker` 70 → 94; cột OUTPUT nới rộng 250 → 340). Kịch bản kiểm tràn chữ báo **0 hộp tràn**.
- **G4:** so vét cạn 34 vertex ⇒ **0 cặp chồng lấn**.
- **G5:** 14/14 nhãn cạnh có `labelBackgroundColor=#FFFFFF`; vị trí nhãn được ghim bằng `mxGeometry x=` tính theo chiều dài đường đi để rơi vào đoạn ngang thoáng.

### D. Kết quả bốn lệnh kiểm tra bắt buộc

```
1) cells: 48 dup: [] missing: [] no-helvetica: []
2) grep -c scala sodokhoi_1_command_decode_classify.drawio = 0
3) overlaps (G4): []                      → 0 cặp
4) edge-box collisions (G1): []           → 0 va chạm
   (bổ sung) G2 rhombus-anchor violations: []
   (bổ sung) G3 text-overflow: []
   (bổ sung) R7 edge-stroke mismatch: []
   (bổ sung) grep -i fff2cc = 0  → không còn phần tử vàng
```

### E. Còn tồn

Không còn Critical / Major / Minor nào chưa xử lý. Hai điểm ghi nhận để đồng bộ toàn bộ 7 sơ đồ ở bước sau (nằm ngoài phạm vi sơ đồ 1):

1. Sơ đồ 1 không chứa cổng VÀO ngoài module nên **R2 (vàng `#fff2cc`)** chưa được minh hoạ ở đây; chú giải màu vàng chỉ được nhắc bằng chữ trong `lg_note`. Nếu cần chú giải màu đồng nhất tuyệt đối giữa 7 sơ đồ thì phải bổ sung ô vàng "trơ" (không tương ứng phần tử nào trong hình) — đã cân nhắc và **không** làm, vì chú giải phải phản ánh đúng phần tử có mặt.
2. Quy ước R3 (cổng ra hai khối lái trở lên ⇒ xám `#bac8d3/#23445d`) chưa xuất hiện trong sơ đồ 1 vì `io_dma_req_bits_dest` chỉ có một khối lái; các trường hợp xám (`io_busy` sv:528, nhóm `io_dma_req_*` sv:513-527 + `sv:458-494`) thuộc sơ đồ tổng quát và sơ đồ 4/5/6.

---

## Lần sửa 3 — vòng rà soát khép lại (2026-08-04, bổ sung)

Toàn bộ tệp `.drawio` được đọc lại từ đầu và đối chiếu độc lập với `StoreController.sv` (`sv:185-189`, `sv:209`, `sv:220`, `sv:225`, `sv:229-230`, `sv:237-238`, `sv:296-331`, `sv:446`, `sv:503`, `sv:505`, `sv:514`, `sv:521`, `sv:528-532`).

### A1. Xác nhận lại quy ước màu bản chốt

- **R3 — `O_dest`**: `sv:521` `assign io_dma_req_bits_dest = dst_is_spad;`, `sv:220` `dst_is_spad = _cmd_q_io_deq_bits_cmd_inst_funct == 7'h17`. Đúng MỘT khối lái (Khối 1) ⇒ `#b1ddf0/#10739e`. Trạng thái tệp hiện tại **đã đúng**; `grep -ic fff2cc` = 0, không còn phần tử vàng nào trong sơ đồ.
- **R2** không phát sinh: mọi tín hiệu vào Khối 1 đều xuất phát từ `cmd_q` (Khối 6, `sv:185-189`), không có cổng vào ngoài module trong phạm vi hình.
- **R1/R4/R5/R6**: 19 hộp có màu, phân bố `#b1ddf0`×7, `#dae8fc`×3, `#ffe6cc`×3, `#cdeb8b`×2, `#d5e8d4`×2, `#e1d5e7`×2 — khớp bảng R1, không có màu lạ.
- **R7**: 14/14 cạnh khớp `strokeColor` khối nguồn (kịch bản báo 0 sai lệch). **R8**: `E_d1_btrue` `#2d7600`, `E_d1_bfalse` `#a50e0e`. **R9** không phát sinh (không có hộp ghi chú phụ dạng assertion/coverage).

### B1. Xác minh lại từng finding vòng 2 (đọc RTL trước khi kết luận)

| # | Xác minh RTL | Kết luận |
|---|---|---|
| M1 | `sv:309` mở khối chứa `stride, activation, pool_stride, pool_size` (`sv:310-313`) — không có điều kiện gác bổ sung; `sv:315` thêm `_cmd_q_io_deq_bits_cmd_rs2[63:32] != 32'hFFFFFFFF` cho `acc_scale`; `sv:321` thêm `\|{rs1[5:4], rs1[7:6]}`; `sv:326` thêm `\|rs1[5:4]`. Tổng 4+1+3+4 = 12 thanh ghi. | Finding **đúng**, nhãn `O_cfg` hiện đã tách đủ 4 nhóm ⇒ **đóng**. |
| M2 | `sv:521` chỉ có một nguồn lái. | Finding **đúng**, đã áp R3 ⇒ **đóng**. |
| m3 | `grep -c CONFIG_STORE` trong `.sv` = 0 và trong `.drawio` = 0. | **Đóng**. |
| m4 | `sv:230` định nghĩa `_io_dma_req_bits_vaddr_T = (\|pool_stride) \| mvout_1d_enabled`; `sv:514` dùng đúng wire này làm điều kiện ternary thứ hai; nhánh thứ ba là `rs1[39:0] + _GEN_7 * stride` (đọc trọn `sv:514`, `_GEN_7 = {28'h0, row_counter}` tại `sv:223`) — khớp nhãn `O_dmagen`. | **Đóng**. |
| m5 | `sv:188` khai báo `_cmd_q_io_deq_bits_cmd_rs2`; không có biểu thức nào của Khối 1 (`sv:220`, `sv:225`) dùng `rs2`. | **Đóng**. |
| m6 | 14/14 id cạnh theo dạng `E_<nguồn>_<đích>`. | **Đóng** (số cạnh thực tế là **14**, các mục trên ghi "13" là sai đếm, đã sửa lại trong tài liệu này). |

**Bác bỏ:** không có. Cả sáu finding vòng 2 đều được netlist xác nhận.

### C1. Hai điểm tinh chỉnh bổ sung của lần rà soát này

| Phần tử | Sửa | Căn cứ |
|---|---|---|
| Nhãn cạnh `E_bfalse_p2` | Trước: "dst_is_spad chỉ có hiệu lực trên nhánh DoConfig = 0". Sau: "Luồng điều khiển (nét đứt), không phải đường dữ liệu: dst_is_spad được tính vô điều kiện (sv:220); giá trị chỉ có hiệu lực khi io_dma_req_valid = 1, tức nhánh DoConfig = 0 (sv:229)". | Phát biểu cũ dễ bị hiểu là `dst_is_spad` chỉ được tính trên một nhánh, trong khi `sv:220` là gán tổ hợp vô điều kiện; điều phụ thuộc nhánh là **tính hiệu lực** của giá trị, do `io_dma_req_valid` (`sv:229`) chứa thừa số `~DoConfig`. |
| `lg_note` | Thêm câu quy ước xám cho cổng ra nhiều khối lái, nêu ví dụ `io_busy` (`sv:528`) thuộc sơ đồ khác; chiều cao 120 → **150** để không tràn chữ. | R3 (nhánh "từ hai khối trở lên"); `sv:528` `io_busy = _cmd_q_io_deq_valid \| _cmd_tracker_io_busy` — hai nguồn (Khối 6 và Khối 5). |

### D1. Kết quả bốn lệnh kiểm tra bắt buộc (sau khi tinh chỉnh)

```
1) cells: 48  dup: []  missing: []  no-helvetica: []       (32 vertex + 14 edge + 2 gốc)
2) grep -c scala sodokhoi_1_command_decode_classify.drawio = 0
3) G4 overlaps: []                    → 0 cặp hộp chồng lấn
4) G1 edge-box collisions: []         → 0 đường cắt xuyên hộp
   (bổ sung) G2 rhombus-anchor violations: []
   (bổ sung) G3 text-overflow: []
   (bổ sung) G5 edge labels w/o white bg: []   ·  G5 label-over-box: []
   (bổ sung) R7 edge-stroke mismatch: []
   (bổ sung) grep -ic fff2cc = 0
```

Ghi chú phương pháp: kịch bản G1 dựng lại polyline của từng cạnh từ `exitX/exitY` → `<Array as="points">` → `entryX/entryY`, chèn khuỷu trực giao khi hai điểm liên tiếp không đồng trục, rồi lấy 200 điểm mẫu trên mỗi đoạn để kiểm tra nằm trong hộp (bỏ qua hộp nguồn/đích và viền 2 px). Kịch bản G5 ước lượng khung nhãn theo vị trí tương đối `mxGeometry x` dọc chiều dài đường đi.

### E1. Còn tồn sau lần sửa 3

Không còn Critical / Major / Minor. Một điểm ghi nhận cho bước đồng bộ 7 sơ đồ: các biểu thức đích trong cột OUTPUT (`sv:229`, `sv:237`, `sv:309`) đều chứa thừa số `~(\|control_state)` do Khối 3 lái, nhưng sơ đồ 1 không vẽ đường vào từ Khối 3 vì bản thân `DoConfig` (`sv:225`) và `dst_is_spad` (`sv:220`) không phụ thuộc `control_state`; quan hệ này được thể hiện đầy đủ ở sơ đồ 3 (Control FSM).
