# F7 — Chịu tải ngược, đo hiệu năng và kiểm tra quy tắc thiết kế

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F7** |
| Tên chức năng | Chịu tải ngược, đo hiệu năng và kiểm tra quy tắc thiết kế |
| Khối hiện thực | Logic gác điều kiện `fire` + 4 tín hiệu đếm sự kiện + 3 assertion, trong thân `StoreController` |
| File RTL tham chiếu | `StoreController.sv` |
| Sơ đồ đi kèm | `F7_ChiuTaiNguocVaDoHieuNang.drawio` (2 sheet) |
| Chức năng liên quan | F4 (máy trạng thái), F5 (bộ đếm quét), F2 (giải mã), F6 (assertion của khối theo dõi) |

---

## 1. Mục đích

Chức năng này gom ba nhóm việc **không trực tiếp tham gia chuyển dữ liệu**, nhưng
thiếu chúng thì khối không thể vận hành ổn định và không thể kiểm chứng được:

| Nhóm | Nhiệm vụ | Tồn tại trên silicon ? |
|---|---|---|
| **Chịu tải ngược** | Bảo đảm không mất, không lặp beat nào khi kênh DMA tạm thời không nhận | **Có** |
| **Đo hiệu năng** | Cung cấp 4 tín hiệu quan sát để phần mềm biết khối đang nghẽn ở đâu | **Có** |
| **Kiểm tra quy tắc** | Bắt các tổ hợp tham số bị cấm ngay khi mô phỏng | **Không** — chỉ tồn tại khi mô phỏng |

---

## 2. Điều kiện kích hoạt

| Nhóm | Khi nào hoạt động | Vị trí RTL |
|---|---|---|
| Chịu tải ngược | Mỗi chu kỳ có yêu cầu trên bus mà `io_dma_req_ready = 0` | `StoreController.sv:238` |
| Đo hiệu năng | **Mọi chu kỳ**, không điều kiện | `StoreController.sv:529-532` |
| Kiểm tra quy tắc | Chỉ khi mô phỏng: hai assertion `:249` và `:255` xét tại mỗi lần bắt tay thành công (`fire`); assertion `:243` xét mỗi chu kỳ sau reset | `StoreController.sv:240-241` |

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Cơ chế chịu tải ngược — "đóng băng" toàn khối

Kênh DMA có thể tạm thời không nhận thêm yêu cầu, ví dụ khi hàng đợi bên trong nó
đã đầy hoặc bộ dịch địa chỉ đang xử lý một lỗi trang. Khi đó `io_dma_req_ready`
hạ xuống 0, và StoreController **phải dừng lại đúng chỗ** — không được bỏ qua beat
hiện tại, cũng không được phát lại beat đã gửi.

Toàn bộ cơ chế nằm gọn trong một tín hiệu duy nhất:

```
fire  =  io_dma_req_ready  &  io_dma_req_valid          (StoreController.sv:238)
```

Tín hiệu này được **gác lên mọi đường cập nhật trạng thái** của khối:

| Đối tượng bị gác | Vị trí RTL |
|---|---|
| `row_counter`, `block_counter` | `StoreController.sv:317` |
| `porow_counter`, `pocol_counter` | `StoreController.sv:332` |
| `wrow_counter` | `StoreController.sv:346` |
| `wcol_counter` | `StoreController.sv:348` |
| Chuyển trạng thái từ `01` sang pha quét | `StoreController.sv:299` |
| Chuyển trạng thái từ IDLE | `StoreController.sv:308` |
| Điều kiện kết thúc pha quét tuyến tính | `StoreController.sv:265` |
| Điều kiện kết thúc pha quét pooling | `StoreController.sv:266` |

Khi `fire = 0`, tất cả những đường trên đều không có hiệu lực. Khối đứng nguyên
tại chỗ, và ngay khi kênh DMA thông trở lại, quá trình quét tiếp tục từ đúng vị
trí đã dừng, **không tốn chu kỳ khởi động lại nào**.

### 3.2 Vì sao nội dung yêu cầu không bị thay đổi trong lúc chờ

Đây là điểm đáng chú ý nhất về mặt thiết kế. Nội dung yêu cầu (`vaddr`, `laddr`,
`len`, …) là **logic tổ hợp thuần**, được tính lại từ đầu ở mỗi chu kỳ chứ không
được chốt vào thanh ghi đệm nào. Vậy làm sao bảo đảm nó không đổi trong lúc chờ?

Câu trả lời: **cả ba nguồn đầu vào đều bất biến**, nên biểu thức tổ hợp tái tạo
đúng cùng một giá trị ở mọi chu kỳ.

| Nguồn | Vì sao bất biến | Vị trí RTL |
|---|---|---|
| `rs1`, `rs2` của lệnh | Lệnh vẫn nằm ở đầu hàng đợi; `io_deq_ready` chỉ lên 1 tại beat cuối, mà beat cuối chưa được chấp nhận | `StoreController.sv:446` |
| 6 bộ đếm quét | Mọi đường cập nhật đều gác bởi `fire` | `StoreController.sv:317`, `:332`, `:346`, `:348` |
| 12 thanh ghi cấu hình | Chỉ ghi được khi máy trạng thái ở trạng thái rảnh | `StoreController.sv:309`, `:315`, `:321`, `:326` |

**Hệ quả:** cơ chế đóng băng **không tốn thêm một flip-flop nào**. Nếu thiết kế
theo cách thông thường — chốt nội dung yêu cầu vào một thanh ghi đệm khi phát —
sẽ phải tốn hơn 100 flip-flop cho `vaddr` (40 bit) + `laddr` (29 bit) +
`acc_scale` (36 bit) + các trường còn lại.

### 3.3 Bốn tín hiệu đếm sự kiện hiệu năng

Đây là các phép quan sát tổ hợp, độc lập nhau, **không tác động ngược** vào hoạt
động của khối:

| Tín hiệu | Biểu thức | Đo cái gì | Dòng khai báo | Dòng gán |
|---|---|---|---|---|
| `io_counter_event_signal_11` | `control_state == 2'h1` | Số chu kỳ kẹt ở **beat đầu tiên** của một lệnh | `StoreController.sv:177` | `:529` |
| `io_counter_event_signal_12` | `control_state == 2'h2 \| control_state == 2'h3` | Số chu kỳ đang ở **pha quét** thực sự | `StoreController.sv:178` | `:530` |
| `io_counter_event_signal_13` | `\|pool_stride` | Số chu kỳ khối đang ở **cấu hình pooling** | `StoreController.sv:179` | `:531` |
| `io_counter_event_signal_14` | `io_dma_req_valid & ~io_dma_req_ready` | Số chu kỳ **bị kênh DMA chặn** | `StoreController.sv:180` | `:532` |

**Cách đọc bốn con số này khi phân tích nút thắt:**

| Quan sát | Kết luận |
|---|---|
| `signal_14` lớn so với `signal_12` | Kênh DMA là nút thắt, không phải StoreController |
| `signal_11` lớn | Nghẽn tập trung ở **thời điểm khởi phát** lệnh, không phải giữa chừng — thường do lệnh trước chưa trả hết dữ liệu |
| `signal_12` nhỏ so với tổng số chu kỳ | Khối rảnh phần lớn thời gian; nút thắt nằm ở tầng phát lệnh phía trên hoặc ở pha chờ phản hồi (F6) |
| `signal_13` lớn | Khối đang chạy chủ yếu ở chế độ pooling — hữu ích khi đối chiếu với hồ sơ tính toán của mô hình |

**Một chi tiết quan trọng khi diễn giải số liệu:** `signal_11` và `signal_14`
**không đếm cùng một tập chu kỳ**. Yêu cầu DMA đầu tiên được phát ngay tại trạng
thái rảnh (xem F4), nên nếu kênh DMA nghẽn ngay từ beat đầu:

| Chu kỳ | `control_state` | `signal_11` | `signal_14` |
|---|---|---|---|
| Chu kỳ nghẽn thứ 1 | `00` (còn ở IDLE) | **0** | 1 |
| Các chu kỳ nghẽn tiếp theo | `01` | 1 | 1 |

Nghĩa là với một đợt nghẽn ở beat đầu kéo dài `N` chu kỳ, `signal_14` đếm `N`
nhưng `signal_11` chỉ đếm `N − 1`. Khi lập báo cáo hiệu năng cần lưu ý sai lệch
một chu kỳ này.

### 3.4 Ba assertion kiểm tra quy tắc thiết kế

Cả ba nằm trong khối `ifndef SYNTHESIS` (`StoreController.sv:240-262`), nghĩa là
**chỉ tồn tại khi mô phỏng, không được tổng hợp thành mạch**.

Điều kiện gác của chúng **không giống nhau** — đây là chi tiết cần nêu chính xác:

> **Quy ước định danh:** trong toàn bộ tài liệu này, các assertion được gọi tên
> theo **số dòng RTL** chứ không đánh số thứ tự, để tránh nhầm lẫn giữa các mục.

| Assertion | Điều kiện gác | Vị trí RTL |
|---|---|---|
| `:243` | Chỉ `~reset` — **không** gắn với `fire` | `StoreController.sv:243` |
| `:249` | `_GEN_12 = fire & ~reset` | `StoreController.sv:241`, `:249` |
| `:255` | `_GEN_12 = fire & ~reset` | `StoreController.sv:241`, `:255` |

Nghĩa là chỉ hai assertion `:249` và `:255` được xét tại mỗi lần bắt tay thành
công; assertion `:243` về nguyên tắc được xét ở **mọi chu kỳ sau reset**, nhưng
như phân tích ở mục c dưới đây, điều kiện của nó không bao giờ đúng nên điều đó
không có ý nghĩa thực tế.

**a) Assertion `StoreController.sv:249-253` — cấm block-mvout khi đọc nguyên hàng accumulator**
(`StoreController.sv:249-253`)

| Hạng mục | Nội dung |
|---|---|
| Điều kiện nổ | `fire & read_full_acc_row & (blocks > 1)` |
| Thông điệp | *"Block-mvouts are not permitted when moving out full accumulator data"* |
| Ý nghĩa | Khi đọc nguyên một hàng accumulator, dữ liệu đã chiếm trọn bề rộng đường truyền; không thể chia thêm thành nhiều mảnh |
| Trạng thái | **Hoạt động đúng** |

**b) Assertion `StoreController.sv:255-259` — cấm block-mvout khi đang pooling hoặc ở chế độ 1-D**
(`StoreController.sv:255-259`)

| Hạng mục | Nội dung |
|---|---|
| Điều kiện nổ | `fire & (pooling \| mvout_1d_enabled) & (blocks > 1)` |
| Thông điệp | *"Block-mvouts are not permitted when pooling"* |
| Ý nghĩa | Ở hai chế độ này, `block_counter` không tham gia vào công thức địa chỉ; nếu `blocks > 1` thì các beat sẽ trùng địa chỉ nhau |
| Trạng thái | **Hoạt động đúng** |

Hai assertion này giải thích vì sao ở chế độ pooling và 1-D, số mảnh luôn phải
bằng 1: đó là **ràng buộc thiết kế có chủ đích**, không phải sự trùng hợp.

**c) Assertion `StoreController.sv:243-247` — assertion không bao giờ kích hoạt**
(`StoreController.sv:243-247`)

Điều kiện của assertion này là:

```
rs1[1:0]  !=  rs1[1:0]
```

Đây là phép so sánh **một tín hiệu với chính nó**. Kết quả luôn bằng 0, nên
assertion **không bao giờ nổ trong bất kỳ tình huống nào**.

Nhìn vào thông điệp lỗi kèm theo — *"assert(config_norm_rs1.cmd_type ===
config_mvout_rs1.cmd_type)"* — có thể thấy ý đồ ban đầu là so sánh mã loại lệnh
của **hai** cấu trúc khác nhau. Trong bản RTL này, hai cấu trúc đó đã bị rút gọn
thành cùng một biểu thức, khiến phép so sánh trở nên vô nghĩa.

**Hậu quả thực tế:** không có lưới an toàn nào cho tình huống đã nêu ở F2 —
một lệnh có `funct = 0` nhưng `rs1[1:0] ≠ 2` sẽ bị **thi hành như một lệnh mvout**
mà không có cảnh báo nào. Đây là hạng mục bắt buộc phải ghi vào phần "Hạn chế đã
biết" của báo cáo, và **tuyệt đối không được coi khối này là "đã có assertion bảo
vệ" ở điểm đó**.

### 3.5 Tổng hợp các assertion trên toàn khối

| # | Vị trí | Nội dung | Trạng thái |
|---|---|---|---|
| 1 | `StoreController.sv:243-247` | So sánh `rs1[1:0]` với chính nó | **Không bao giờ nổ** |
| 2 | `StoreController.sv:249-253` | Cấm block-mvout + `read_full_acc_row` | Hoạt động |
| 3 | `StoreController.sv:255-259` | Cấm block-mvout + pooling/1-D | Hoạt động |
| 4 | `DMACommandTracker_1.sv:85-90` | Phản hồi quay về khi không có lệnh đang bay | Hoạt động (xem F6) |
| 5 | `DMACommandTracker_1.sv:91-96` | Phản hồi thừa hơn số beat đã phát | Hoạt động (xem F6) |
| 6 | `DMACommandTracker_1.sv:102` | Assertion đồng thời, lặp nội dung của #4 | Hoạt động (xem F6) |

Tức là trong tổng số 6 assertion của cả thiết kế, có **1 assertion vô hiệu**.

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

> **[CHÈN HÌNH F7.1]** — *Đóng băng khi kênh DMA nghẽn*
>
> File nguồn draw.io: `F7_ChiuTaiNguocVaDoHieuNang.drawio`, sheet 1

> **[CHÈN HÌNH F7.2]** — *Đo hiệu năng và kiểm tra quy tắc thiết kế*
>
> File nguồn draw.io: `F7_ChiuTaiNguocVaDoHieuNang.drawio`, sheet 2

### 4.3 Đối chiếu sơ đồ với phần mô tả

**Sheet 1 — Đóng băng khi kênh DMA nghẽn**

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| BẮT ĐẦU | Bo tròn | — | — |
| Đặt yêu cầu lên bus: `io_dma_req_valid = 1` | Hình bình hành | 3.1 | `StoreController.sv:229`, `:513` |
| `io_dma_req_ready = 1` ? | Thoi | 3.1 | `StoreController.sv:119`, `:238` |
| ĐÓNG BĂNG: 6 bộ đếm • `control_state` • lệnh | Chữ nhật | 3.1, 3.2 | `StoreController.sv:317`, `:332`, `:346`, `:348`, `:299`, `:446` |
| `signal_14 += 1` | Chữ nhật | 3.3 | `StoreController.sv:532` |
| ↺ | Elipse | 3.1 | — |
| `fire = 1` → tiến đúng 1 bước | Chữ nhật | 3.1 | `StoreController.sv:238` |
| → Beat kế tiếp (F5) | Bo tròn | 3.1 | — |
| Ghi chú nét đứt | Ghi chú | 3.2 | `StoreController.sv:446`, `:317`, `:309` |

**Sheet 2 — Đo hiệu năng và kiểm tra quy tắc thiết kế**

| Khối trên sơ đồ | Hình | Mục mô tả | Vị trí RTL |
|---|---|---|---|
| MỖI CHU KỲ | Bo tròn | 3.3 | — |
| `control_state = 01` ? → `signal_11 += 1` | Thoi + chữ nhật | 3.3 | `StoreController.sv:227`, `:529` |
| `control_state = 10 hoặc 11` ? → `signal_12 += 1` | Thoi + chữ nhật | 3.3 | `StoreController.sv:530` |
| `pool_stride ≠ 0` ? → `signal_13 += 1` | Thoi + chữ nhật | 3.3 | `StoreController.sv:531` |
| `valid = 1 và ready = 0` ? → `signal_14 += 1` | Thoi + chữ nhật | 3.3 | `StoreController.sv:532` |
| MỖI LẦN `fire` | Bo tròn | 3.4 | `StoreController.sv:241` |
| `blocks > 1` và `read_full_acc_row` ? → DỪNG MÔ PHỎNG | Thoi + bo tròn | 3.4a | `StoreController.sv:249-253` |
| `blocks > 1` và (pooling hoặc 1-D) ? → DỪNG MÔ PHỎNG | Thoi + bo tròn | 3.4b | `StoreController.sv:255-259` |
| Ghi chú nét đứt | Ghi chú | 3.3, 3.4c | `StoreController.sv:240`, `:243-247` |

> *Cách đọc bảng:* hai sơ đồ có tổng **24 khối** nhưng bảng chỉ có **18 dòng** —
> vì sáu dòng của sheet 2 gộp **một cặp khối** vào cùng một dòng (một hình thoi và
> khối kết quả đi liền sau nó); cột *Hình* của các dòng đó ghi rõ "Thoi + chữ nhật"
> hoặc "Thoi + bo tròn".

> **Lưu ý về sự tương ứng sơ đồ ↔ mô tả:** sheet 2 chỉ vẽ **hai** nhánh assertion,
> trong khi mục 3.4 mô tả **ba**. Đây là chủ ý: assertion thứ ba
> (`StoreController.sv:243-247`) có điều kiện không bao giờ đúng nên không tồn tại
> nhánh nào trên luồng hoạt động thực tế. Ghi chú nét đứt trên sheet 2 nêu rõ điều này.

---

## 5. Bảng tín hiệu liên quan

| Tín hiệu | Loại | Ý nghĩa | Vị trí RTL |
|---|---|---|---|
| `io_dma_req_ready` | Cổng vào | Kênh DMA sẵn sàng nhận | `StoreController.sv:119` |
| `io_dma_req_valid` | Cổng ra | Đang trình yêu cầu hợp lệ | `StoreController.sv:120`, `:513` |
| `_last_row_T_30` (**fire**) | Dây tổ hợp | Bắt tay thành công | `StoreController.sv:238` |
| `_GEN_12` | Dây tổ hợp (chỉ mô phỏng) | `fire & ~reset`, cổng chung của 2 assertion hoạt động | `StoreController.sv:241` |
| `io_counter_event_signal_11` | Cổng ra | Chu kỳ ở trạng thái `01` | `StoreController.sv:177`, `:529` |
| `io_counter_event_signal_12` | Cổng ra | Chu kỳ ở pha quét | `StoreController.sv:178`, `:530` |
| `io_counter_event_signal_13` | Cổng ra | Đang ở cấu hình pooling | `StoreController.sv:179`, `:531` |
| `io_counter_event_signal_14` | Cổng ra | Chu kỳ bị DMA chặn | `StoreController.sv:180`, `:532` |
| `_blocks_T_3[6:1]` | Dây tổ hợp | Khác 0 nghĩa là `blocks > 1` | `StoreController.sv:222`, `:249`, `:255` |
| `_io_dma_req_bits_vaddr_T` | Dây tổ hợp | Đang pooling hoặc 1-D | `StoreController.sv:230`, `:255` |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | **Assertion tại `:243-247` không bao giờ kích hoạt** | Phải ghi vào "Hạn chế đã biết". Không được tính vào số assertion có hiệu lực khi báo cáo độ phủ kiểm chứng |
| 2 | `signal_11` và `signal_14` lệch nhau đúng 1 chu kỳ với đợt nghẽn ở beat đầu | Nếu dùng `signal_11` để ước lượng tổng thời gian nghẽn sẽ thiếu; nên dùng `signal_14` cho mục đích đó |
| 3 | Cả 3 assertion của `StoreController` nằm trong `ifndef SYNTHESIS` | Trên silicon **không có** cơ chế bắt lỗi nào. Phần mềm phải tự bảo đảm không phát tổ hợp tham số bị cấm |
| 4 | Cơ chế đóng băng dựa hoàn toàn vào tính bất biến của ba nguồn | Nếu sau này thêm bất kỳ đường ghi nào vào hàng đợi hoặc thanh ghi cấu hình mà không gác theo trạng thái, cơ chế này sẽ hỏng âm thầm |
| 5 | Không có giới hạn thời gian chờ khi nghẽn | Nếu kênh DMA treo vĩnh viễn, khối đứng im vô hạn mà không có tín hiệu báo lỗi |
| 6 | Bốn tín hiệu đếm sự kiện chỉ là mức logic 1 bit, việc **đếm** do tầng ngoài thực hiện | Bản thân StoreController không có bộ đếm hiệu năng nào; tên gọi "counter event" dễ gây hiểu nhầm |

---

## 7. Đối chiếu RTL — bảng kiểm tra

| # | Khẳng định trong tài liệu | Vị trí xác minh | Kết quả |
|---|---|---|---|
| 1 | `fire = io_dma_req_ready & io_dma_req_valid` | `StoreController.sv:238` | ĐÚNG |
| 2 | `fire` gác lên cập nhật `row_counter` / `block_counter` | `StoreController.sv:317` | ĐÚNG |
| 3 | `fire` gác lên cập nhật `porow_counter` / `pocol_counter` | `StoreController.sv:332` | ĐÚNG |
| 4 | `fire` gác lên cập nhật `wrow_counter` | `StoreController.sv:346` | ĐÚNG |
| 5 | `fire` gác lên cập nhật `wcol_counter` | `StoreController.sv:348` | ĐÚNG |
| 6 | `fire` gác lên chuyển trạng thái từ `01` | `StoreController.sv:299` | ĐÚNG |
| 7 | `fire` gác lên chuyển trạng thái từ IDLE | `StoreController.sv:308` | ĐÚNG |
| 8 | `fire` nằm trong cả hai điều kiện kết thúc pha quét | `StoreController.sv:265`, `:266` | ĐÚNG |
| 9 | Lệnh không bị nhả khi đang chờ | `StoreController.sv:446` | ĐÚNG |
| 10 | Không có thanh ghi đệm nội dung yêu cầu | `StoreController.sv:514-527` — toàn bộ là `assign` | ĐÚNG |
| 11 | `signal_11 = (control_state == 2'h1)` | `StoreController.sv:227`, `:529` | ĐÚNG |
| 12 | `signal_12 = (control_state == 2'h2) \| (&control_state)` | `StoreController.sv:530` | ĐÚNG |
| 13 | `signal_13 = \|pool_stride` | `StoreController.sv:531` | ĐÚNG |
| 14 | `signal_14 = io_dma_req_valid & ~io_dma_req_ready` | `StoreController.sv:532` | ĐÚNG |
| 15 | Ba assertion nằm trong `ifndef SYNTHESIS` | `StoreController.sv:240`, `:262` | ĐÚNG |
| 16 | Assertion `:249` và `:255` gác bởi `_GEN_12 = fire & ~reset`; assertion `:243` chỉ gác bởi `~reset` | `StoreController.sv:241`, `:243`, `:249`, `:255` | ĐÚNG |
| 17 | Assertion `:243` so sánh `rs1[1:0]` với chính nó | `StoreController.sv:243` | ĐÚNG |
| 18 | Assertion `:249` kiểm tra `read_full_acc_row & blocks > 1` | `StoreController.sv:249` | ĐÚNG |
| 19 | Assertion `:255` kiểm tra `(pooling \| 1-D) & blocks > 1` | `StoreController.sv:255` | ĐÚNG |
| 20 | `blocks > 1` được biểu diễn bằng `\|(_blocks_T_3[6:1])` | `StoreController.sv:249`, `:255` | ĐÚNG |
| 21 | Toàn thiết kế có 6 assertion, trong đó 1 vô hiệu | `StoreController.sv:243`, `:249`, `:255`; `DMACommandTracker_1.sv:85`, `:91`, `:102` | ĐÚNG |

### 7.1 Kiểm chứng bằng mô phỏng

| Hạng mục | Nội dung |
|---|---|
| Công cụ | Verilator 5.022 |
| File biên dịch | `StoreController.sv`, `Queue2_GemminiCmd.sv`, `DMACommandTracker_1.sv`, `ram_2x274.sv` |

**a) Đóng băng khi nghẽn giữa chừng** — hạ `io_dma_req_ready` xuống 0 trong 10 chu kỳ
giữa một lệnh 4 beat:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Không sinh thêm beat nào trong lúc nghẽn | 0 beat thêm | 0 beat thêm | **PASS** |
| `row_counter` đóng băng | không đổi | không đổi | **PASS** |
| `vaddr` giữ nguyên (nội dung yêu cầu bất biến) | không đổi | không đổi | **PASS** |
| `signal_14` đếm đủ số chu kỳ nghẽn | 10 | 10 | **PASS** |
| `signal_14 = valid & ~ready` | 1 | 1 | **PASS** |
| Sau khi hết nghẽn, quét tiếp đúng chỗ, tổng beat đúng | 4 | 4 | **PASS** |

**b) Nghẽn ngay tại beat đầu tiên** — giữ `io_dma_req_ready = 0` từ đầu, 7 chu kỳ:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| `control_state` bằng `01` | `01` | `01` | **PASS** |
| Không beat nào được phát | 0 | 0 | **PASS** |
| `signal_11` đếm số chu kỳ ở trạng thái `01` | 6 | 6 | **PASS** |
| `signal_14` đếm số chu kỳ bị chặn | 7 | 7 | **PASS** |
| **`signal_14 = signal_11 + 1`** | đúng | đúng | **PASS** |
| `signal_12` bằng 0 (chưa vào pha quét) | 0 | 0 | **PASS** |
| Sau khi hết nghẽn, phát đủ beat | 2 | 2 | **PASS** |

Dòng in đậm xác nhận trực tiếp phân tích ở mục 3.3: chu kỳ nghẽn đầu tiên diễn ra
khi máy trạng thái **còn ở trạng thái rảnh**, nên `signal_11` không đếm chu kỳ đó.
Đây là kết quả đo được, không phải suy luận.

**c) `signal_12` đo pha quét** — lệnh `rows = 6`, `cols = 8`, không nghẽn:

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Số beat | 6 | 6 | **PASS** |
| Số chu kỳ FSM chiếm giữ | 6 | 6 | **PASS** |
| `signal_12` = số chu kỳ ở pha quét = `N − 1` | 5 | 5 | **PASS** |
| `signal_11` = 0 (không nghẽn) | 0 | 0 | **PASS** |

**d) `signal_13` phản ánh cấu hình pooling**

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| `signal_13` khi chưa bật pooling | 0 | 0 | **PASS** |
| `signal_13` sau khi cấu hình `pool_stride = 1` | 1 | 1 | **PASS** |
| `signal_13` sau khi tắt pooling | 0 | 0 | **PASS** |

**e) Assertion `StoreController.sv:249-253` — kiểm tra bằng kích thích âm**

Phát một lệnh block-mvout (`cols = 40` ⇒ `blocks = 2`) kèm `rs2[29] = 1`
(`read_full_acc_row`). Kết quả mô phỏng:

```
%Error: StoreController.sv:251: Assertion failed in TOP.StoreController:
        Assertion failed: Block-mvouts are not permitted when moving out
        full accumulator data
%Error: StoreController.sv:251: Verilog $stop
```

| Phép kiểm tra | Kỳ vọng | Kết quả | Kết luận |
|---|---|---|---|
| Assertion nổ tại beat đầu tiên | Nổ | Nổ, dừng mô phỏng | **PASS** |

**f) Hệ quả của assertion vô hiệu `:243-247` — kiểm tra bằng kích thích âm**

Phát một lệnh có `funct = 0x00` nhưng `rs1[1:0] = 1` (không phải `2`):

| Phép kiểm tra | Kỳ vọng | Kết quả đo | Kết luận |
|---|---|---|---|
| Thanh ghi `stride` **không** bị thay đổi (không được coi là lệnh cấu hình) | không đổi | không đổi | **PASS** |
| Lệnh **sinh ra beat DMA** (bị thi hành như mvout) | 2 beat | 2 beat | **PASS** |
| Máy trạng thái đã chạy qua pha quét | có | có | **PASS** |
| Có assertion nào nổ để cảnh báo không ? | — | **KHÔNG có** | Xác nhận hạn chế |

Kết quả này chứng minh bằng thực nghiệm điều đã phân tích ở mục 3.4c và ở F2:
một lệnh cấu hình sai mã loại **không bị chặn, không bị cảnh báo**, mà được thi
hành như một lệnh chuyển dữ liệu với tham số lấy nhầm từ các trường cấu hình.

**Kết luận kiểm tra:** 21/21 khẳng định khớp với RTL, và 25/25 phép kiểm tra mô
phỏng cho kết quả đúng như mô tả. Hai sơ đồ trong
`F7_ChiuTaiNguocVaDoHieuNang.drawio` có tổng 22 khối chức năng, tất cả đều được
đối chiếu ở bảng mục 4.3.
