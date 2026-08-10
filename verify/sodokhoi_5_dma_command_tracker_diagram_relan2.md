# Tái kiểm lần 2: sodokhoi_5_dma_command_tracker.drawio

**Ngày kiểm:** 2026-08-04
**RTL đối chiếu:**
- `document/StoreController/DMACommandTracker_1.sv` — đọc toàn bộ 136 dòng (cổng sv:64-76; thanh ghi sv:78-80; tổ hợp sv:81-82 và sv:99; assertion sv:83-98, sv:101-102; always tuần tự sv:100-110; khối khởi tạo ngẫu nhiên sv:111-130; assign đầu ra sv:131-134).
- `document/StoreController/StoreController.sv` — đọc sv:168-247 (cổng module sv:172-176, khai báo sv:183-190, `io_dma_req_valid_0` sv:229, `cmd_tracker_io_alloc_valid` sv:237), sv:295-319 (nhánh FSM sv:297-308), sv:440-451 (`.io_deq_ready` sv:446), sv:496-533 (instance `cmd_tracker` sv:500-512, `io_busy` sv:528).
- Đối chiếu quy ước với `sodokhoi_6_input_queue.drawio` (mẫu `IN_clk`/`E_clk`, sv:26 và sv:103 của file .drawio đó).

Toàn bộ nội dung file `.drawio` (224 dòng) đã được đọc trực tiếp, không dựa vào báo cáo của người sửa.

## Trạng thái các finding lần 1

| # lần 1 | Mức | Đã xử lý đúng? | Ghi chú |
|---|---|---|---|
| 1 | Critical | **ĐÚNG** | `OUT_allocready` đã bỏ hẳn cụm "điều kiện dequeue cmd_q (sv:305)". Tự xác minh: sv:305 là `else if (~_cmd_q_io_deq_valid \| DoConfig \| ~(cmd_tracker_io_alloc_valid & _cmd_tracker_io_alloc_ready))` với thân RỖNG ở sv:306 (giữ `control_state`), nhánh `else` sv:307-308 mới ghi `control_state <= _last_row_T_30 ? {1'h1,\|pool_stride} : 2'h1`; sv:229 chứa `_cmd_tracker_io_alloc_ready` như một số hạng của nhánh IDLE; sv:446 hoàn toàn không chứa tín hiệu này. Nội dung (a)/(b) và câu phủ định đều khớp RTL. Còn một khiếm khuyết thứ cấp về ký hiệu trích dẫn — xem finding MỚI #4. |
| 2 | Major | **ĐÚNG** | Đã thêm `IN_clk` (x=60, y=230, 260×54, `#fff2cc`/`#d6b656`) và `E_clk` (`strokeColor=#d6b656`, `IN_clk` → `P_SLOT`), trùng khuôn mẫu của `sodokhoi_6_input_queue.drawio`; dòng chú giải vàng `lg_lb_port` đã bổ sung `clock, reset (StoreController.sv:501-502)`. Xác minh cổng thực tại sv:65-66, nối tại StoreController.sv:501-502. Nội dung chữ trong hộp mới có 1 sai lệch — xem finding MỚI #2. |
| 3 | Minor | **ĐÚNG** | `D1` = "Slot rỗng và có yêu cầu cấp phát? `_GEN_0 = io_alloc_valid & ~cmds_0_valid` (sv:99)", giữ chú thích `io_alloc_ready = ~cmds_0_valid` (sv:131); kích thước 240×130. Khớp sv:99 và sv:131. Việc mở rộng điều kiện làm nhãn nhánh Sai `E8` lệch — xem finding MỚI #3. |
| 4 | Minor | **ĐÚNG** | `P1` tách hai nhóm: `cmds_0_valid` chịu `~reset` (sv:103), `tag_rob_id`/`bytes_left` không chịu reset đồng bộ (sv:104-109). Khớp sv:103-109. Còn thiếu điều kiện `else` — xem finding MỚI #5. |
| 5 | Minor | **ĐÚNG** | `P2` đã có đoạn "KHÔNG CÓ ĐIỀU KIỆN BẢO VỆ": xác minh sv:106 là `if (io_request_returned_valid)` không kiểm `cmds_0_valid` cũng không kiểm `bytes_left > 0`; cuộn vòng `14'h3FFF` và assertion sv:91-96 đều đúng. Việc nới hộp chưa đủ gây tràn chữ — xem finding MỚI #1. |
| 6 | Minor | **ĐÚNG** | `E13` = "Sai: `~cmds_0_valid` (slot rỗng) hoặc `cmds_0_bytes_left ≠ 0` → chưa phát completed", khớp sv:81. |
| 7 | Minor | **ĐÚNG** | `E15` bổ sung "→ `_cmd_tracker_io_busy` (StoreController.sv:511, khai báo sv:184)"; `OUT_allocready` bổ sung "(nối tại StoreController.sv:504, khai báo sv:183)". Xác minh sv:183/184 là khai báo `wire`, sv:504/511 là chỗ nối. |
| 8 | Minor | **ĐÚNG** | Quét toàn bộ 56 cell: không cell nào thiếu `fontFamily=Helvetica` (kể cả 7 ô mẫu chú giải). |

**Kết quả: 8/8 finding lần 1 đã được xử lý đúng, 0 finding còn tồn đọng.** Tuy nhiên 5/8 lần sửa để lại khiếm khuyết phái sinh, liệt kê dưới đây.

## Finding MỚI (6)

| # | Mức | Loại | Phần tử | Vấn đề | Cách sửa đúng |
|---|-----|------|---------|--------|----------------|
| 1 | Major | layout | `P2` | Đoạn "KHÔNG CÓ ĐIỀU KIỆN BẢO VỆ" (sửa finding #5) thêm ~5 dòng nhưng hộp chỉ nới 190→225 px. Đo lại bằng metric Liberation Sans (tương thích metric với Helvetica), fontSize=10, `width=300` (usable 284 sau `spacingLeft=8`): nội dung cần **22 dòng ≈ 270-300 px** so với `height=225` → chữ tràn khỏi đáy hộp (y=705) xuống tới **y ≈ 750-780**. draw.io KHÔNG cắt chữ tràn, nên phần tràn chồng lên hàng chú giải `lg_lb_trk` (x=96-1096, y=780-802) và sát `lg_title` (y=756). Đây là hồi quy do lần sửa. | Nới `P2` lên `height ≥ 300` và dời khối chú giải xuống `y ≥ 830`; hoặc tách đoạn cảnh báo cuộn vòng thành hộp ghi chú riêng (`#f5f5f5`/`#999999`) đặt cạnh `NOTE_assert`. |
| 2 | Minor | rtl-fact | `IN_clk` (hộp mới) | Nhãn ghi "clock, reset … — nguồn đồng hồ và **tín hiệu khởi tạo lại cho 3 thanh ghi tuần tự** (sv:100-110)". Sai với RTL: `reset` chỉ là số hạng của phương trình `cmds_0_valid` (sv:103); `cmds_0_tag_rob_id` (sv:104-105) và `cmds_0_bytes_left` (sv:106-109) KHÔNG có số hạng reset. Câu này còn mâu thuẫn với chính hộp `P1` ("không chịu reset đồng bộ") vừa được sửa ở finding #4. | Viết lại: "`clock` lái posedge cho cả 3 thanh ghi (sv:100-110); `reset` chỉ tham gia phương trình `cmds_0_valid` (sv:103), hai thanh ghi dữ liệu không có reset đồng bộ (sv:104-109)". |
| 3 | Minor | consistency | `E8` (nhánh Sai của `D1`) | Sau khi `D1` được mở rộng thành `_GEN_0 = io_alloc_valid & ~cmds_0_valid` (finding #3), nhãn nhánh Sai vẫn giữ nguyên "Sai: `cmds_0_valid=1` → bỏ qua io_alloc_valid, giữ nguyên slot" — bỏ sót trường hợp `io_alloc_valid = 0` khi slot rỗng, cũng cho `_GEN_0 = 0` theo sv:99. Đây chính là lỗi đối xứng với finding #6 lần 1 (đã sửa cho `E13` mà bỏ quên `E8`). | Sửa nhãn `E8` thành "Sai: `_GEN_0` = 0 (`cmds_0_valid` = 1 hoặc `~io_alloc_valid`) → giữ nguyên slot". |
| 4 | Minor | citation | `OUT_allocready`, `E15` | Phụ đề quy định "Ký hiệu `sv:NN` trong hình chỉ số dòng của `DMACommandTracker_1.sv`; tham chiếu nối dây ghi rõ `StoreController.sv:NN`". Nội dung mới vi phạm 4 chỗ: `OUT_allocready` ghi "`cmd_tracker_io_alloc_valid` (sv:237)", "(sv:305-308: …)", "khai báo sv:183"; `E15` ghi "khai báo sv:184". `DMACommandTracker_1.sv` chỉ có 136 dòng nên 4 trích dẫn này trỏ tới dòng không tồn tại theo đúng quy ước của chính hình. | Ghi đủ tiền tố: `StoreController.sv:237`, `StoreController.sv:305-308`, `StoreController.sv:183`, `StoreController.sv:184`. |
| 5 | Minor | rtl-fact | `P1` | Dòng "Khi `_GEN_0 = 1` (không chịu reset đồng bộ): … `cmds_0_bytes_left <= io_alloc_bits_bytes_to_read[13:0]` (sv:108-109)" bỏ mất điều kiện `else`: sv:108 là `else if (_GEN_0)` đứng sau `if (io_request_returned_valid)` (sv:106), nên phép nạp chỉ xảy ra khi `~io_request_returned_valid`. Đọc riêng `P1` sẽ hiểu sai (thông tin ưu tiên chỉ nằm ở `P2`). | Sửa thành "Khi `_GEN_0 = 1` **và** `~io_request_returned_valid`: `cmds_0_bytes_left <= io_alloc_bits_bytes_to_read[13:0]` (sv:106-109)". |
| 6 | Minor | layout | `OUT_allocready`, `IN_clk` | Tràn chữ mức nhẹ theo cùng phép đo ở finding #1: `OUT_allocready` cần 11 dòng ≈ 138-155 px so với `height=130` → chữ chạm/vượt `y=290` là mép trên `NOTE_assert` (1360,290); `IN_clk` cần 4 dòng ≈ 59-68 px so với `height=54` (khoảng trống tới `IN_inq` y=290 vẫn dư nên chỉ là mỹ quan). | `OUT_allocready` → `height ≥ 165` và dời `NOTE_assert` xuống `y ≥ 330`; `IN_clk` → `height ≥ 68`. |

## Kiểm tra chồng lấn hộp

Quét mọi cặp trong **37 vertex** bằng so sánh bounding-box `mxGeometry` (x, y, width, height):

```
=== OVERLAP PAIRS ===
total overlaps: 0
```

**Không có cặp hộp nào chồng lấn theo hình học khai báo** — báo cáo của người sửa đúng ở điểm này.

Tuy nhiên phép quét bounding-box không phát hiện được **tràn chữ ngoài hộp** (draw.io không cắt nhãn khi `verticalAlign=top` và nội dung dài hơn `height`). Đo lại chiều cao chữ thực tế cho 17 hộp có `fillColor`:

| Hộp | width×height | Số dòng cần | Chiều cao chữ ước lượng | Kết luận |
|---|---|---|---|---|
| `P2` | 300×225 | 22 | 270-300 px | **tràn 45-75 px**, chạm chú giải `lg_lb_trk` (y=780) — finding MỚI #1 |
| `OUT_allocready` | 300×130 | 11 | 138-155 px | tràn 8-25 px, chạm `NOTE_assert` (y=290) — finding MỚI #6 |
| `IN_clk` | 260×54 | 4 | 59-68 px | tràn 5-14 px, còn khoảng trống tới `IN_inq` (y=290) — finding MỚI #6 |
| `P3` | 300×140 | 11 | 138-155 px | biên (≤ 15 px), chấp nhận được |
| `NOTE_assert` | 300×235 | 17 | 210-234 px | vừa khít |
| 12 hộp còn lại | — | — | — | đủ chỗ |

Ghi chú bố cục (không tính là finding): `E_clk` chạy ngang tại y=136 song song với `E7` tại y=122 trên đoạn x=490…1170 (cách nhau 14 px) và cắt đoạn đứng của `E7` tại (490,136). Hai nhãn không đè nhau (`E7` ở (1000,122), `E_clk` ở (~691,136)) nhưng nên tăng khoảng cách hai tuyến lên ≥ 24 px khi có dịp chỉnh bố cục.

## Rà toàn diện 5 nhóm

- **(A) rtl-fact** — Xác minh lại từng trích dẫn trên hình: sv:78-80 (3 thanh ghi), sv:81 (`io_cmd_completed_valid_0`), sv:82 (`_GEN`), sv:83-98 + sv:101-102 (assertion), sv:99 (`_GEN_0`), sv:103 (phương trình `cmds_0_valid`), sv:104-105, sv:106-107, sv:108-109, sv:131-134 (4 assign) — tất cả đúng vị trí và đúng biểu thức. Phía `StoreController.sv`: sv:229, 237, 305-308, 446, 500-512, 528, khai báo sv:183-184, cổng sv:172-176 (`io_completed_bits [5:0]`) — đều khớp. Ngoài 3 finding MỚI #2/#4/#5, không phát hiện tín hiệu bịa hay số dòng sai.
- **(B) color-block** — `hdr_proc`, `D1`, `P1`, `P2`, `P_SLOT`, `D2`, `P3` đều `#d5e8d4`/`#82b366` (Khối 5). `IN_fsm` `#ffe6cc`/`#d79b00`; `IN_inq` `#dae8fc`/`#6c8ebf`; `IN_dmagen` `#e1d5e7`/`#9673a6`; `IN_clk`, `IN_resp`, `IN_cplrdy` `#fff2cc`/`#d6b656`. `OUT_allocready` tô cam theo khối đích; `OUT_completed` xanh lá (chỉ Khối 5 lái, sv:509-510); `OUT_busy` `#bac8d3`/`#23445d` (2 khối lái, sv:528). Hộp mới `IN_clk` đúng màu cổng ngoài. **Không sai lệch.**
- **(C) color-bus** — 17/17 edge đúng màu khối nguồn: `E_clk`=#d6b656 (cổng ngoài, mới thêm — đúng), `E1`=#d79b00, `E2`=#6c8ebf, `E3`=#9673a6, `E4`/`E5`=#d6b656, `E6`–`E16`=#82b366. Nhãn nhánh Đúng `E6`/`E12` = `#2d7600`, nhánh Sai `E8`/`E13` = `#a50e0e`. **Không sai lệch.**
- **(D) xml & nhãn** — `cells: 56 dup: [] missing: []`; 17 edge, 37 vertex; mọi `source=`/`target=` trỏ id có thật; 0 cell thiếu `fontFamily=Helvetica`; độ rộng bit được ghi ở mọi bus > 1 bit (`[5:0]`, `[13:0]`, `14'h0`, `14'h1`, `14'h3FFF`). Văn phong tiếng Việt kỹ thuật, không khẩu ngữ. **Đạt.**
- **(E) citation ".scala"** — `grep -c scala` trên file `.drawio` = **0**. **Đạt.** (Khiếm khuyết trích dẫn duy nhất là thiếu tiền tố `StoreController.` — finding MỚI #4, không phải vi phạm `.scala`.)

## Kết luận

Còn **0 Critical + 1 Major + 5 Minor**.

- 8/8 finding của lần kiểm 1 đã được xử lý ĐÚNG về mặt nội dung kỹ thuật; Critical #1 và Major #2 đều được khắc phục đúng RTL.
- Hồi quy đáng kể duy nhất là **Major MỚI #1**: `P2` được bổ sung nội dung nhưng nới chiều cao chưa đủ, chữ tràn ~45-75 px xuống vùng chú giải. Phép quét chồng lấn bounding-box của người sửa không bắt được lỗi này vì draw.io không cắt nhãn tràn.
- 5 finding Minor MỚI đều là hệ quả trực tiếp của lần sửa: nhãn `IN_clk` quy cho `reset` phạm vi rộng hơn RTL (#2), `E8` không được cập nhật đồng bộ với `D1` (#3), 4 trích dẫn `sv:NN` thiếu tiền tố `StoreController.` (#4), `P1` bỏ điều kiện `else` của sv:108 (#5), và 2 hộp tràn chữ mức nhẹ (#6).
- Bảng màu khối, màu bus, toàn vẹn XML, `fontFamily` và quy ước cấm `.scala` đều đạt 100%; không phần tử nào bị đổi màu sai trong lần sửa.

Khuyến nghị: xử lý Major MỚI #1 trước khi đưa hình vào tài liệu chính thức; gộp 5 Minor vào cùng lượt chỉnh bố cục. **Người kiểm không sửa file `.drawio`** theo đúng quy ước thư mục `verify/`.
