# Kiểm tra sơ đồ (bản rút gọn): StoreController_Diagram.drawio

**Ngày kiểm:** 2026-08-07

**Tiêu chuẩn:** khối = từ khoá cô đọng, chi tiết nằm ở tài liệu văn bản — KHÔNG tính
thiếu độ rộng bit / thiếu trích dẫn trong khối là lỗi. Chỉ ghi nhận: phát biểu SAI
hoặc GÂY HIỂU NHẦM so với RTL, tên tín hiệu/khối/instance không tồn tại, trích dẫn
`sv:NN` chỉ sai vị trí, lỗi XML, và lỗi bố cục làm chữ tràn / đường nối cắt qua khối.

**RTL đối chiếu:**

| Tệp | Phạm vi đã đọc | Nội dung khai thác |
|---|---|---|
| `document/StoreController/StoreController.sv` | 1-535 (toàn bộ) | 117 cổng (sv:64-181), 19 thanh ghi (sv:190-208), tổ hợp (sv:209-273), khối tuần tự (sv:274-351), instance `cmd_q` (sv:390-499), instance `cmd_tracker` (sv:500-512), gán đầu ra (sv:513-532) |
| `document/StoreController/Queue2_GemminiCmd.sv` | 59-277 | Bộ đệm hai ngăn, ô nhớ 274 bit (`ram_2x274 ram_ext`, sv:214) |
| `document/StoreController/ram_2x274.sv` | 1-35 | `Memory[0:1]`, dữ liệu `[273:0]` |
| `document/StoreController/DMACommandTracker_1.sv` | 64-135 | Một ngăn `cmds_0_*` (sv:78-80), giảm đếm mỗi xung `io_request_returned_valid` (sv:106-107), `io_busy = cmds_0_valid` (sv:134) |
| `document/StoreController/PLAN_StoreController_Doc.md` | 110-120 | Quy ước tên trạng thái IDLE / WAIT_FIRST_BEAT / SWEEP_LINEAR / SWEEP_POOL |
| `document/StoreController/StoreController.md` | 18-24 | Nguồn netlist: build **3C8G** (`3C8G_32x32_fixedpoint_ndyn_062826`) |

**Tệp kiểm:** `document/StoreController/diagram/StoreController_Diagram.drawio`
(231 dòng XML, 48 `mxCell`, 23 cạnh, 1 trang 2200×1600).

---

## Findings (10)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa | Xử lý |
|---|---|---|---|---|---|---|
| 1 | Major | readability | Cạnh `bus_mstatus` ("status_* (passthrough)") | Cạnh vẽ thẳng từ `cmd_q` (751, 336) qua điểm neo (1596, 339) tới `out_status`, **đi xuyên giữa khối `DMACommandTracker_1`** (vùng x 811-1091, y 229-389) ở cao độ y ≈ 337-350. Người đọc dễ hiểu nhầm đường `status_*` có liên quan tới bộ theo dõi lệnh, trong khi RTL (sv:458-494) nối thẳng `cmd_q.io_deq_bits_cmd_status_*` ra cổng | Đổi sang `edgeStyle=orthogonalEdgeStyle` và cho đi vòng phía trên (ví dụ điểm neo (781, 214) → (1596, 214) → xuống y=339), hoặc hạ tuyến xuống dải trống y ≈ 470 rồi mới rẽ phải | CHƯA SỬA — chờ áp dụng |
| 2 | Major | readability | Cạnh `int_dec_cfg` ("rs1/rs2 fields") | Tuyến (761, 814) → (1011, 824) → (1151, 844) **cắt ngang qua khối `Sweep Counters`** (x 831-1091, y 769-919); nhãn đặt tại vị trí tương đối −0.795 (≈ x 800, y 840) rộng ≈ 100 px trên khe hở chỉ 70 px nên chữ cũng đè lên viền khối | Bỏ điểm neo (1011, 824), cho cạnh đi vòng dưới `Sweep Counters` (ví dụ (761, 814) → (800, 940) → (1120, 940) → (1151, 869)) hoặc đi vòng trên qua y ≈ 745; đồng thời dời nhãn về khe hở x 761-831 | CHƯA SỬA — chờ áp dụng |
| 3 | Major | readability | Cạnh `int_fsm_dma` ("req.valid") | Tuyến thẳng đứng x = 873 từ (873, 719) tới (873, 939) **xuyên dọc qua khối `Sweep Counters`** (x 831-1091, y 769-919) | Dời tuyến sang khe hở giữa `Command Decode` và `Sweep Counters` (ví dụ x ≈ 800) hoặc cho ra khỏi `Control FSM` ở cạnh trái rồi đi xuống dọc x ≈ 790 trước khi rẽ vào `DMA Request Builder` | CHƯA SỬA — chờ áp dụng |
| 4 | Minor | rtl-fact | Khối `Control FSM` — dòng "IDLE, WAIT_FIRST_BEAT, SWEEP_LINEAR, SWEEP_POOL" | Bốn tên này **không tồn tại trong netlist**; RTL chỉ có `control_state` mang các giá trị `2'h0…2'h3` (sv:190, 276, 300, 303, 308). Đây là quy ước đặt tên của tài liệu (PLAN_StoreController_Doc.md:115-118) và sơ đồ anh em `sodokhoi_3_control_fsm.drawio` có ghi rõ điều đó, còn sơ đồ này thì không | Thêm một mệnh đề vào ô Legend/RTL-note: "IDLE/WAIT_FIRST_BEAT/SWEEP_LINEAR/SWEEP_POOL là tên quy ước tài liệu cho `control_state` = 00/01/10/11" | CHƯA SỬA — chờ áp dụng |
| 5 | Minor | rtl-fact | Cạnh `bus_counter_out` ("event signals") | Cả bốn `io_counter_event_signal_11…14` được vẽ như xuất phát từ khối `Control FSM`. Thực tế `signal_13 = \|pool_stride` (sv:531) lấy trực tiếp từ thanh ghi cấu hình `pool_stride`, không đi qua FSM; `signal_14 = io_dma_req_valid & ~io_dma_req_ready` (sv:532) là tổ hợp bắt tay | Thêm một dòng ghi chú ngắn trong Legend ("event_13 = \|pool_stride, lấy từ Config Registers") hoặc vẽ thêm một đường mảnh từ `Config Registers` nhập vào cạnh `event signals` | CHƯA SỬA — chờ áp dụng |
| 6 | Minor | rtl-fact | Ô Legend — dòng "Solid wide arrow = multi-bit bus, thin line = 1-bit signal" | Quy ước này bị chính sơ đồ vi phạm: `int_dec_fsm` ("DoConfig", sv:225 — 1 bit), `int_fsm_dma` ("req.valid", sv:229 — 1 bit), `int_fsm_row` ("advance" — điều kiện `_last_row_T_30`, 1 bit) và `bus_ctrl_tracker` ("alloc" — cặp valid/ready, mỗi tín hiệu 1 bit) đều dùng mũi tên bản rộng. Người đọc có thể hiểu nhầm các tín hiệu này là bus nhiều bit | Hoặc đổi bốn cạnh trên sang đường mảnh, hoặc sửa quy ước thành "mũi tên bản rộng = nhóm tín hiệu / luồng dữ liệu chính; đường mảnh = tín hiệu đơn" | CHƯA SỬA — chờ áp dụng |
| 7 | Minor | citation | Ô Legend — "config regs sv:191-204, counters sv:194-208" | Hai dải trích dẫn **chồng lấn và chứa lẫn nhau**: dải "config regs" 191-204 bao cả `row_counter` (sv:194) và `block_counter` (sv:195) là bộ đếm; dải "counters" 194-208 bao cả chín thanh ghi `pool_*` (sv:196-204) là thanh ghi cấu hình | Sửa thành: "config regs sv:191-193, 196-204; counters sv:194-195, 205-208" | CHƯA SỬA — chờ áp dụng |
| 8 | Minor | readability | Ô cổng `out_counter` (180×80, fontSize 13, đậm) | Dòng "io_counter_event_signal_*" dài 25 ký tự ⇒ ≈ 189 px, vượt bề rộng dùng được ≈ 172 px ⇒ draw.io sẽ ngắt dòng ngay giữa tên tín hiệu | Tăng `width` lên 200-210 px hoặc hạ `fontSize` xuống 12 | CHƯA SỬA — chờ áp dụng |
| 9 | Minor | readability | Ô `legend` (1180×130, fontSize 12) | Dòng 1 (bảng màu, 174 ký tự ≈ 1148 px) chiếm 98,8 % bề rộng dùng được (1162 px) — sát ngưỡng ngắt dòng; dòng 5 (188 ký tự ≈ 1241 px) chắc chắn ngắt thành hai dòng. Tổng chiều cao thực ≈ 121 px trên ô cao 130 px; nếu dòng 1 ngắt thêm một dòng thì tổng ≈ 137 px và chữ tràn khỏi khung | Tăng `height` ô Legend lên 150-160 px, hoặc tách bảng màu thành hai dòng (`&#xa;` sau "#ffe6cc") | CHƯA SỬA — chờ áp dụng |
| 10 | Minor | readability | Nhãn cạnh `bus_cmdq_tracker` ("rob_id[5:0]") | Nhãn 11 ký tự, fontSize 13 đậm ⇒ ≈ 83 px, trong khi khe hở giữa `cmd_q` (hết x = 751) và `cmd_tracker` (bắt đầu x = 811) chỉ 60 px; `labelBackgroundColor=none` nên chữ đè lên viền hai khối | Hạ `fontSize` nhãn xuống 11, hoặc đặt `verticalAlign=bottom` để nhãn nằm dưới mũi tên, hoặc nới khe hở giữa hai khối lên ≈ 100 px | CHƯA SỬA — chờ áp dụng |

**Ghi chú mức độ:** ba mục Major đều thuộc lỗi định tuyến (đường nối xuyên khối),
sửa bằng cách chỉnh điểm neo, không phải chỉnh nội dung chữ.

---

## Đã kiểm và KHÔNG phát hiện lỗi

**a) Tên khối và instance**

- `Queue2_GemminiCmd` (instance `cmd_q`, sv:390) và `DMACommandTracker_1`
  (instance `cmd_tracker`, sv:500) — tên module đúng chính xác, đúng số lượng
  (netlist chỉ có hai instance con).
- "Command buffer / depth 2, 274-bit": khớp `ram_2x274` (`Memory[0:1]`,
  `[273:0]`) và `Queue2_GemminiCmd.sv:170, 214`.
- "1 in-flight command / counts DMA responses": khớp một ngăn `cmds_0_*`
  (`DMACommandTracker_1.sv:78-80`), `io_alloc_ready = ~cmds_0_valid` (sv:131),
  và `cmds_0_bytes_left <= cmds_0_bytes_left - 1` mỗi xung phản hồi (sv:106-107).

**b) Nhãn cổng biên** — cả 12 ô cổng đều dùng đúng tên cổng RTL và phủ hết tập
cổng của module: `clock`/`reset` (sv:65-66), `io_cmd_*` (sv:67-118),
`io_cmd_ready` (sv:67), `io_dma_req_ready` (sv:119), `io_dma_req_*` (sv:120-171),
`io_dma_req_bits_status_*` (sv:133-169), `io_dma_resp_valid` (sv:172, chỉ có
valid — đúng như chú thích "pulse only"), `io_completed_ready/valid/bits`
(sv:173-175, `bits` rộng 6 bit ⇒ "[5:0]" đúng), `io_busy` (sv:176),
`io_counter_event_signal_11…14` (sv:177-180). Không có tên bịa.

**c) Nội dung từ khoá trong khối**

- `Config Registers (12)`: đếm đúng — `stride`, `activation`, `acc_scale`
  (sv:191-193) cộng chín trường `pool_*` (`pool_stride`, `pool_size`,
  `pool_out_dim`, `pool_porows`, `pool_pocols`, `pool_orows`, `pool_ocols`,
  `pool_upad`, `pool_lpad`, sv:196-204) = 12.
- `Sweep Counters`: phân nhóm đúng chế độ hoạt động — `row_counter`/
  `block_counter` chỉ cập nhật khi `~(|pool_stride)`, tức tuyến tính và 1-D
  (sv:317-319); `porow_counter`/`pocol_counter` cập nhật ở cả nhánh pooling
  (sv:334-337) lẫn nhánh 1-D (sv:340-343); `wrow_counter`/`wcol_counter` chỉ
  cập nhật khi pooling (sv:346-349).
- `Control FSM / control_state[1:0]`: đúng tên và đúng độ rộng (sv:190).
- `DMA Request Builder`: tám hậu tố liệt kê (`vaddr`, `laddr`, `len`, `block`,
  `acc_act`, `acc_scale`, `pool_en`, `store_en`) đều là cổng có thật
  (sv:513-527). Việc không liệt kê `dest` và `status_*` là lược bớt hợp lệ theo
  tiêu chuẩn rút gọn.
- `Command Decode`: `DoConfig` phân loại CONFIG (`funct == 7'h0` và
  `rs1[1:0] == 2'h2`, sv:225); `dst_is_spad` (`funct == 7'h17`, sv:220) lái
  `io_dma_req_bits_dest` (sv:521) ⇒ mô tả "MVOUT vs CONFIG, SPAD vs ACC" đúng
  chức năng.

**d) Nhãn cạnh và hướng nối** — kiểm từng cạnh trong 23 cạnh:

- `enq.ready` (`cmd_q` → `io_cmd_ready`): đúng, `io_cmd_ready` chính là
  `cmd_q.io_enq_ready` (sv:393).
- `not empty` + `tracker busy` → `io_busy`: đúng,
  `io_busy = _cmd_q_io_deq_valid | _cmd_tracker_io_busy` (sv:528) — đủ cả hai vế.
- `rob_id[5:0]` (`cmd_q` → `cmd_tracker`): đúng, `io_alloc_bits_tag_rob_id`
  lấy từ `_cmd_q_io_deq_bits_rob_id_bits` (sv:505), rộng 6 bit.
- `alloc` hai chiều (`Control FSM` ↔ `cmd_tracker`): đúng, `alloc_valid` sinh từ
  `~(|control_state) & deq_valid & ~DoConfig` (sv:237, 503), `alloc_ready` hồi
  tiếp vào FSM (sv:229, 305).
- `resp pulse` (`io_dma_resp_valid` → `cmd_tracker`): đúng (sv:507).
- `completed (rob_id)` (`cmd_tracker` → `io_completed_*`): đúng (sv:509-510).
- `write-en @ IDLE` (nét đứt, FSM → Config Registers): đúng, mọi lệnh ghi thanh
  ghi cấu hình đều bị chặn bởi `~(|control_state)` (sv:309, 315, 321, 326).
- `advance` (FSM → Sweep Counters): chấp nhận được — điều kiện cập nhật bộ đếm
  là `_last_row_T_30 = io_dma_req_ready & io_dma_req_valid` (sv:238, 317, 332,
  346, 348), mà `io_dma_req_valid` được sinh trong đúng khối FSM (sv:229); nhãn
  không khẳng định điều gì sai.
- `config values`, `counter values`, `dest, laddr, len`, `req.valid`,
  `DoConfig`, `status_* (passthrough)`, `GemminiCmd`, `DMA Request`: tất cả
  khớp nguồn/đích trong RTL.

**e) Ghi chú RTL trong Legend**

- "io_dma_resp carries valid only, no byte count" — ĐÚNG: module chỉ có cổng
  `io_dma_resp_valid` (sv:172) và instance `cmd_tracker` không có cổng
  `bytes_read` (sv:500-512).
- "io_dma_req_bits_status_* passes straight through cmd_q" — ĐÚNG (sv:458-494).
- "store_en and dst_is_spad come from the counters and decoder, not from the
  FSM" — ĐÚNG: `store_en` = hàm của `wrow_counter`/`wcol_counter`/
  `block_counter` (sv:527), `dst_is_spad` = hàm của `funct` (sv:220).
- Các trích dẫn còn lại chỉ đúng vị trí: `FSM sv:190` (khai báo `control_state`),
  `DMA request sv:513-527` (đúng trọn khối gán `io_dma_req_*`, dòng 528 đã là
  `io_busy`), `cmd_q sv:390`, `cmd_tracker sv:500`.
- "build 3C8G" — khớp `StoreController.md:21-22`
  (`3C8G_32x32_fixedpoint_ndyn_062826`).
- Bảng màu Legend liệt kê đúng bảy mã màu đang dùng thật trong sơ đồ; quy ước
  "dashed line = control gating" chỉ áp cho đúng một cạnh nét đứt
  (`int_fsm_cfg_wen`).

**f) Sức khoẻ XML / kết xuất**

- 48 `mxCell`, **không có id trùng**; 23 cạnh đều có `source=` và `target=` trỏ
  tới id có thật.
- **Không có trích dẫn `.scala` nào** (0 lần xuất hiện) — tuân thủ quy tắc dự án.
- Có ô Legend (`legend` + `legend_title`); `fontFamily=Helvetica` xuất hiện ở cả
  46/46 ô có `style` (trừ hai `mxCell` gốc id 0 và 1).
- Bao chứa hình học đúng: mọi khối con nằm trong `sc_boundary` (371-1551,
  219-1099); `Command Decode`, `Control FSM`, `Sweep Counters`,
  `Config Registers`, `DMA Request Builder` nằm trọn trong `ctrl_fsm`
  (471-1451, 519-1069); ô Legend (y 1120-1250) không đè lên biên module; toàn bộ
  nội dung nằm trong trang 2200×1600.
- **Không có cặp khối nào chồng lên nhau** (đã đối chiếu từng cặp hình chữ nhật).
- Kiểm vừa khít chữ cho toàn bộ 21 ô có viền: chỉ `out_counter` vượt ngưỡng
  (finding 8) và `legend` sát ngưỡng (finding 9). Hai ô sát mép nhưng vẫn lọt:
  `out_status` (168/172 px) và `out_completed` (163/172 px) — chấp nhận được.
- Hai cạnh `e_ctrl_busy` và `e_cmdq_busy` trùng đoạn cuối (y = 569, x 1571→1631)
  khi cùng nhập vào `io_busy`; cùng màu, không gây hiểu sai, không tính lỗi.

---

## Kết luận

**(a) Tính đúng đắn kỹ thuật: ĐẠT.** Không có tên khối, tên instance, tên tín
hiệu hay tên cổng nào bịa hoặc sai chính tả; không có khối nào mô tả sai chức
năng; mọi trích dẫn `sv:NN` trong ô Legend đều trỏ đúng đối tượng. Ba mục
rtl-fact ghi nhận đều ở mức Minor và mang tính chính xác hoá, không phải phát
biểu sai: (i) bốn tên trạng thái FSM là quy ước tài liệu cần được tuyên bố rõ,
(ii) `io_counter_event_signal_13` thực chất lấy từ `pool_stride`, (iii) quy ước
"mũi tên bản rộng = bus nhiều bit" bị chính sơ đồ dùng lỏng. Thêm một mục
citation về hai dải dòng chồng lấn. Bản rút gọn **không** làm mất tính đúng đắn
so với các vòng kiểm trước.

**(b) Tính dễ đọc / gọn gàng: CHƯA ĐẠT để đưa vào bộ tài liệu chính thức.**
Mục tiêu "khối = từ khoá" đã đạt tốt: mọi nhãn khối đều ngắn, vừa khít khung,
mật độ chữ thấp, chi tiết đã dồn về ô Legend. Điểm chưa đạt nằm ở **định tuyến
đường nối**: ba cạnh (`bus_mstatus`, `int_dec_cfg`, `int_fsm_dma`) đi xuyên qua
hai khối không liên quan (`DMACommandTracker_1` và `Sweep Counters`), đây là lỗi
dễ gây hiểu sai quan hệ kết nối khi đọc sơ đồ đơn lẻ. Kèm theo là một nhãn cổng
bị ngắt giữa tên (`out_counter`), một nhãn cạnh đè viền khối (`rob_id[5:0]`) và ô
Legend sát trần chiều cao.

**Khuyến nghị:** áp dụng ba sửa định tuyến (findings 1-3) cùng bốn chỉnh hình học
nhỏ (findings 8-10 và 9), rồi bổ sung ba mệnh đề vào ô Legend (findings 4-7).
Toàn bộ đều là chỉnh `mxGeometry`/điểm neo và chuỗi ghi chú, không phải vẽ lại
sơ đồ. Sau khi áp dụng, sơ đồ đủ điều kiện phát hành.

**Trạng thái:** chỉ đọc — chưa chỉnh sửa `.drawio`.
