# F2 — Giải mã và phân loại lệnh

| Hạng mục | Nội dung |
|---|---|
| Mã chức năng | **F2** |
| Tên chức năng | Giải mã và phân loại lệnh (Command decode & classify) |
| Vị trí hiện thực | Logic tổ hợp thuần nằm trong thân khối `StoreController`, không phải một sub-module riêng |
| Sơ đồ đi kèm | `F2_GiaiMaVaPhanLoaiLenh.drawio` |
| Chức năng liên quan | F1 (nguồn cấp lệnh), F3 (nhánh cấu hình), F4 (nhánh thi hành), F5 (bên tiêu thụ tham số đã bóc) |

---

## 0. Trước khi đọc — thống nhất mấy cách gọi

Tài liệu này viết cho người chưa từng mở mã nguồn của khối. Vì vậy trước hết cần
thống nhất một số tên gọi sẽ lặp lại rất nhiều lần ở phía sau.

| Cách gọi trong tài liệu | Thực chất là gì |
|---|---|
| **Hàng đợi** | Bộ đệm hai ô đặt ngay sau cổng vào của khối. Mọi lệnh đi vào StoreController đều phải qua đây trước. Chi tiết ở F1 |
| **Lệnh đầu hàng đợi** | Lệnh đang nằm ở vị trí sắp được lấy ra. Toàn bộ phần giải mã chỉ nhìn vào lệnh này, không nhìn lệnh nào khác |
| **`funct`** | Trường 7 bit trong mã máy của lệnh, cho biết lệnh này thuộc loại nào. Đây là trường duy nhất mà khâu giải mã đọc tới |
| **`rs1`, `rs2`** | Hai toán hạng 64 bit đi kèm lệnh. Chúng chứa toàn bộ tham số: địa chỉ, kích thước, cờ điều khiển |
| **Lệnh cấu hình** | Lệnh chỉ nạp tham số vào các thanh ghi bên trong khối, không chuyển một byte dữ liệu nào |
| **Lệnh mvout** | Lệnh yêu cầu chuyển dữ liệu từ bộ nhớ cục bộ của gia tốc ra ngoài. Đây mới là lệnh sinh ra hoạt động thực sự |
| **Beat** | Một yêu cầu truyền đơn lẻ gửi xuống khối DMA. Một lệnh mvout thường tách thành hàng chục tới hàng trăm beat |
| **Trạng thái rảnh** | Máy trạng thái điều khiển đang không thi hành lệnh nào, sẵn sàng nhận lệnh mới. Chi tiết ở F4 |
| **Ô theo dõi** | Một chỗ ghi sổ để đếm số phản hồi DMA trả về, phục vụ việc báo hoàn tất. Khối chỉ có **đúng một ô**. Chi tiết ở F6 |

Hai tên tín hiệu sẽ xuất hiện liên tục từ đây tới hết tài liệu, nên giới thiệu
luôn:

| Tín hiệu | Đọc là | Trả lời câu hỏi |
|---|---|---|
| `DoConfig` | "lệnh này là lệnh cấu hình" | Lệnh sẽ đi đường nào — đường cấu hình hay đường chuyển dữ liệu |
| `dst_is_spad` | "đích đến là bộ nhớ cục bộ" | Dữ liệu sẽ được ghi vào đâu |

---

## 1. Mục đích

Lệnh đi vào StoreController không phải chỉ có một loại. Có lệnh chỉ mang **tham
số cấu hình**, tức là chỉ nạp vài con số vào thanh ghi rồi thôi. Có lệnh yêu cầu
**thực sự chuyển dữ liệu ra ngoài**. Hai loại này khác nhau rất xa, cả về thời
gian chiếm dụng lẫn tài nguyên tiêu tốn:

| | Lệnh cấu hình | Lệnh mvout |
|---|---|---|
| Kéo dài bao lâu | Đúng **1 chu kỳ** | **Hàng chục tới hàng trăm** chu kỳ |
| Có sinh yêu cầu DMA không | Không | Có, rất nhiều |
| Có chiếm ô theo dõi không | Không | Có |
| Có báo hoàn tất về ROB không | **Không bao giờ** | Có |
| Máy trạng thái có rời trạng thái rảnh không | Không | Có |

Vì hai loại dẫn tới hai đường xử lý hoàn toàn khác nhau, việc tách chúng phải
diễn ra ngay lập tức, trước khi bất kỳ hành động nào được khởi động. Đó chính là
việc mà F2 làm.

Điểm đáng chú ý nhất của khâu này là nó **rất nhỏ**. Toàn bộ việc phân loại chỉ
gồm **hai phép so sánh**, cả hai đều là logic tổ hợp thuần: không tốn chu kỳ nào,
không dùng thanh ghi nào, không có bảng giải mã, không có máy trạng thái giải mã.
Nhưng kết quả của hai phép so sánh đó lan ra khắp khối và chi phối gần như mọi
hành vi phía sau.

---

## 2. Điều kiện kích hoạt

F2 **luôn luôn hoạt động** — không có tín hiệu cho phép, không có điều kiện kích
hoạt. Bất cứ lúc nào có lệnh nằm ở đầu hàng đợi thì hai kết quả phân loại đã sẵn
sàng trên dây ngay trong cùng chu kỳ đó.

Sở dĩ được như vậy là vì ô nhớ của hàng đợi đọc theo kiểu bất đồng bộ: nội dung
lệnh xuất hiện ở đầu ra ngay khi địa chỉ đọc thay đổi, không phải chờ cạnh đồng hồ
(xem F1). Nghĩa là lệnh vừa vào tới đầu hàng đợi thì trong cùng chu kỳ đó, khối đã
biết nó thuộc loại nào.

Hai biểu thức phân loại viết đầy đủ như sau — đây là toàn bộ phần "giải mã" của
khối, không còn gì khác:

```
DoConfig     =  (funct == 0x00)  VÀ  (rs1[1:0] == 0b10)
dst_is_spad  =  (funct == 0x17)
```

> **Một điểm rất đáng chú ý.** Rà toàn bộ khối thì trường `funct` chỉ được đem so
> sánh tại **đúng hai chỗ trên đây**. Không có phép giải mã `funct` nào khác. Cả
> một khối điều khiển DMA phức tạp mà khâu nhận dạng lệnh chỉ gọn trong hai dòng.

---

## 3. Mô tả chi tiết hoạt động

### 3.1 Toàn cảnh — khối này chỉ hỏi đúng hai câu

Trước khi đi vào chi tiết, cần nắm cái khung tổng thể. Khi một lệnh xuất hiện ở
đầu hàng đợi, khối đặt ra hai câu hỏi, và hai câu hỏi này **không cùng đẳng cấp**
với nhau:

| Câu hỏi | Tín hiệu trả lời | Quyết định điều gì | Tầm ảnh hưởng |
|---|---|---|---|
| *"Đây có phải lệnh cấu hình dành cho tôi không?"* | `DoConfig` | **Số phận của cả lệnh** | Rất rộng — **8 điểm** trong khối đọc tới nó |
| *"Nếu là lệnh chuyển dữ liệu thì ghi đi đâu?"* | `dst_is_spad` | **Chỉ mỗi địa chỉ đích** | Rất hẹp — chỉ **2 điểm** đọc tới nó |

Đây là chỗ hay bị hiểu nhầm nhất. Nhìn qua thì hai tín hiệu trông giống nhau: đều
là kết quả so sánh `funct`, đều tổ hợp thuần, đều tính ở mọi chu kỳ. Nhưng vai trò
của chúng khác hẳn nhau. `DoConfig` là tín hiệu rẽ nhánh cấp cao — nó quyết định
lệnh sẽ đi đường nào. Còn `dst_is_spad` chỉ là một công tắc nhỏ đổi cách tính một
con số, hoàn toàn không đụng tới đường điều khiển.

Hình dưới cho thấy hai tín hiệu này toả đi đâu:

```
                   Lệnh đang ở đầu hàng đợi
                      (funct, rs1, rs2)
                              │
              ┌───────────────┴────────────────┐
              │                                │
funct = 0x00 VÀ rs1[1:0] = 2 ?           funct = 0x17 ?
              │                                │
              ▼                                ▼
           DoConfig                       dst_is_spad
       rẽ nhánh cấp cao              công tắc địa chỉ đích
              │                                │
              ▼                                ▼
        8 điểm đọc tới                   2 điểm đọc tới
  • chặn phát yêu cầu DMA              • chọn công thức địa chỉ đích
  • chặn xin ô theo dõi                • một bit gửi kèm mỗi yêu cầu
  • giữ máy trạng thái đứng yên
  • mở 4 nhóm chốt thanh ghi cấu hình
  • nhả lệnh khỏi hàng đợi
```

> **Một lưu ý về trạng thái ngay sau reset.** Ô nhớ của hàng đợi **không có đường
> reset**, còn cổng đọc của nó thì luôn tích cực. Vì vậy trong khoảng thời gian từ
> lúc hết reset cho tới khi lệnh đầu tiên được nạp vào, đầu ra hàng đợi mang giá
> trị không xác định, kéo theo `DoConfig` và `dst_is_spad` cũng hiện lên dạng
> không xác định trên waveform. Điều này **không gây lỗi**, vì tín hiệu báo có
> lệnh đang bằng 0 nên không mạch nào đọc tới hai giá trị đó. Nhưng khi soi
> waveform thì cần biết trước để khỏi chẩn đoán nhầm.

### 3.2 Câu hỏi thứ nhất — "đây có phải lệnh cấu hình của tôi không?"

```
DoConfig  =  (funct == 0x00)  VÀ  (rs1[1:0] == 0b10)
```

Phải **cả hai vế cùng đúng** thì `DoConfig` mới lên 1. Vì sao lại cần tới hai vế
chứ không phải một?

Lý do nằm ở cách Gemmini tổ chức tập lệnh. Trong gia tốc này, **mọi lệnh cấu hình
đều dùng chung một mã `funct = 0`**, bất kể nó cấu hình cho khối nào. Riêng mã
`funct` thì chưa đủ để biết lệnh dành cho ai, bởi vì LoadController,
ExecuteController và StoreController đều có lệnh cấu hình riêng của mình. Thứ
phân biệt chúng nằm ở **hai bit thấp nhất của `rs1`**, và StoreController chỉ
nhận đúng một mã: `0b10`.

Diễn giải lại cho dễ nhớ:

| Vế | Hỏi điều gì |
|---|---|
| `funct == 0x00` | *"Có phải lệnh cấu hình không?"* |
| `rs1[1:0] == 0b10` | *"Có phải cấu hình dành cho tôi không?"* |

Thiếu vế nào thì lệnh cũng không được coi là cấu hình — và hệ quả của việc "không
được coi là cấu hình" thì khá nghiêm trọng, sẽ nói kỹ ở mục 3.7.

> **Ranh giới bằng chứng — cần phân biệt hai loại khẳng định.** Đoạn trên có chỗ
> chắc chắn, có chỗ chỉ là diễn giải, nên cần tách bạch:
>
> | Khẳng định | Có kiểm chứng được từ chính khối này không? |
> |---|---|
> | StoreController coi lệnh là cấu hình **chỉ khi** `rs1[1:0] = 0b10` | **Có.** Đây là biểu thức đọc thẳng ra được |
> | `rs1[1:0]` là một **trường chọn khối**, mỗi khối một mã riêng | **Không** |
> | Ba mã còn lại (`00`, `01`, `11`) thuộc về khối nào | **Không** |
>
> Bên trong StoreController, trường `rs1[1:0]` chỉ xuất hiện ở đúng hai chỗ: phép
> so sánh thật vừa nêu, và một assertion so sánh trường này với chính nó (chi tiết
> ở mục 6, điểm 3 — assertion đó vô hiệu). Nghĩa là bản thân khối **không hề mô
> tả** ý nghĩa của ba mã còn lại.
>
> Cách diễn giải "`rs1[1:0]` là trường chọn khối" được lấy từ tài liệu
> `NPU_Gemmini_LoadController_Doc_v1.3.pdf` mục 1.1, nơi cho biết lệnh cấu hình
> của LoadController dùng `funct = 0` kèm `rs1[1:0] = 0b01`. Nếu tài liệu đó sai
> thì phần diễn giải này sai theo — nhưng khẳng định ở dòng đầu bảng vẫn đúng
> nguyên vẹn, vì nó đọc trực tiếp từ phần cứng.

### 3.3 Câu hỏi thứ hai — "dữ liệu sẽ được ghi đi đâu?"

```
dst_is_spad  =  (funct == 0x17)
```

Câu này đơn giản hơn hẳn: chỉ một phép so sánh, không kèm điều kiện phụ nào. Tên
tín hiệu đã nói rõ ý nghĩa — đích của dữ liệu là bộ nhớ cục bộ (scratchpad) thay
vì bộ nhớ ngoài như trường hợp thông thường.

**Cần nhấn mạnh ngay một điều dễ hiểu nhầm: lệnh `funct = 0x17` vẫn là một lệnh
mvout bình thường.** Nó không thoả điều kiện `DoConfig` (vì `funct` khác 0), nên
nó vẫn:

- đi theo đường chuyển dữ liệu,
- vẫn xin ô theo dõi,
- vẫn phát ra cả một chuỗi yêu cầu DMA,
- vẫn dùng chung máy trạng thái và chung bộ đếm quét với mvout thường,
- vẫn báo hoàn tất về ROB khi xong.

Nó chỉ khác đúng hai điểm, và cả hai đều nằm ở phía đầu ra:

| Nơi `dst_is_spad` có tác dụng | Tác dụng cụ thể |
|---|---|
| Công thức tính địa chỉ đích | Chọn một nhánh tính khác hẳn — chi tiết ở mục 3.8 |
| Một bit gửi kèm mỗi yêu cầu DMA | Bit này được đưa thẳng ra ngoài để khối DMA biết cần định tuyến dữ liệu đi đâu |

Nói cách khác, phạm vi ảnh hưởng của `dst_is_spad` hẹp đúng bằng hai chỗ đó. Nó
**không** chạm tới máy trạng thái, **không** chạm tới địa chỉ nguồn, **không**
chạm tới độ dài beat, số mảnh, cờ gộp hay cờ ghi, và cũng **không** ảnh hưởng tới
số beat nạp cho ô theo dõi. Toàn bộ phần điều khiển của lệnh chạy y hệt như một
lệnh mvout thường.

### 3.4 Hai câu trả lời được dùng vào lúc nào

Cả hai tín hiệu là logic tổ hợp, được tính lại mỗi chu kỳ theo lệnh ở đầu hàng
đợi, nhưng khoảng thời gian được mạch khác thực sự tham chiếu tới lại khác nhau
rõ rệt.

**Bảng 1 — So sánh tổng quan**

| Tiêu chí | `DoConfig` | `dst_is_spad` |
|---|---|---|
| Số điểm sử dụng trong RTL | 8 | 2 |
| Điều kiện kích hoạt | FSM ở trạng thái rảnh | Không phụ thuộc trạng thái FSM |
| Phạm vi hiệu lực | 1 chu kỳ duy nhất — thời điểm nhận lệnh | Mọi beat, suốt vòng đời lệnh |
| Bản chất tín hiệu | Quyết định rẽ nhánh, xảy ra một lần | Tham số tính toán, lặp lại theo beat |

**Bảng 2 — Tám điểm sử dụng của `DoConfig` và điều kiện hoạt động**

| # | Điểm sử dụng | Vai trò của `DoConfig` | Điều kiện hoạt động đầy đủ |
|---|---|---|---|
| 1 | Phát yêu cầu DMA cho beat đầu tiên | Chặn khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 0`, ô theo dõi đã sẵn sàng cấp |
| 2 | Xin ô theo dõi | Chặn khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 0` |
| 3 | Giữ FSM đứng yên ở trạng thái rảnh | Cho phép khi `DoConfig = 1` | Không có lệnh, HOẶC `DoConfig = 1`, HOẶC ô theo dõi chưa xin được |
| 4 | Chốt nhóm 1 — bước nhảy, mã hàm kích hoạt, bước pooling, kích thước cửa sổ pooling | Cho phép khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 1` (không có điều kiện phụ) |
| 5 | Chốt nhóm 2 — hệ số tỉ lệ | Cho phép khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 1`, và giá trị nạp khác mã bỏ qua ghi `0xFFFFFFFF` |
| 6 | Chốt nhóm 3 — chiều ảnh ra, số hàng/cột ảnh ra | Cho phép khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 1`, và (bước pooling ≠ 0 HOẶC cửa sổ pooling ≠ 0) |
| 7 | Chốt nhóm 4 — lưới pooling, hai giá trị đệm | Cho phép khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 1`, và bước pooling ≠ 0 |
| 8 | Nhả lệnh cấu hình khỏi hàng đợi | Cho phép khi `DoConfig = 1` | FSM rảnh, có lệnh, `DoConfig = 1` |

Hai điểm 1–2 dùng `DoConfig` theo chiều **chặn** (lệnh cấu hình không được phép
sinh giao dịch DMA); sáu điểm 3, 4–7, 8 dùng theo chiều **cho phép** (chỉ lệnh
cấu hình mới kích hoạt các hành động này).

Về thiết kế, khác biệt phản ánh đúng bản chất hai tín hiệu: `DoConfig` chốt
xong ngay khi FSM rời trạng thái rảnh nên không cần đọc lại; `dst_is_spad` phải
tính lại ở từng beat vì mỗi beat có một địa chỉ đích riêng.

*Lưu ý kiểm chứng:* các cổng ra liên quan tới yêu cầu DMA không khoá theo tín
hiệu hợp lệ — chỉ lấy mẫu waveform tại chu kỳ có bắt tay valid/ready thành
công.

### 3.5 Theo chân một lệnh cấu hình

> **[CHÈN HÌNH F2.2]** — *Theo chân một lệnh cấu hình — năm bước trong một chu kỳ*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **2**

Giả sử khối đang rảnh và một lệnh cấu hình vừa trở thành lệnh đầu hàng đợi. Trong
**cùng một chu kỳ**, những việc sau xảy ra, xếp theo đúng thứ tự phụ thuộc của
logic tổ hợp.

**Bước 1 — Tính hai tín hiệu phân loại.** `DoConfig` lên 1. `dst_is_spad` bằng 0,
vì `funct` đang là 0 chứ không phải `0x17`.

**Bước 2 — Hai đường bị chặn ngay lập tức.** Cả hai tín hiệu dưới đây đều chứa số
hạng "không phải cấu hình" nên bị kéo về 0:

| Tín hiệu bị chặn | Ý nghĩa của việc bị chặn |
|---|---|
| Tín hiệu xin ô theo dõi | Khối không xin ô. Đây là điều cần thiết: lệnh cấu hình không sinh giao dịch DMA nào nên chẳng có gì để theo dõi. Quan trọng hơn, nó **không chiếm mất ô theo dõi duy nhất** của khối, nhờ vậy lệnh mvout ngay sau đó vẫn xin được ô |
| Số hạng đầu tiên của tín hiệu phát yêu cầu DMA | Không có yêu cầu DMA nào được phát ra |

> **Chỗ này cần nói cho thật chính xác.** Tín hiệu phát yêu cầu DMA là phép
> **hoặc** của bốn số hạng, mỗi số hạng ứng với một trạng thái của máy trạng thái.
> Điều kiện "không phải cấu hình" **chỉ nằm trong số hạng đầu tiên** — số hạng của
> trạng thái rảnh. Ba số hạng còn lại hoàn toàn không nhắc gì tới `DoConfig`.
>
> Vì vậy **không được** phát biểu rằng *"`DoConfig = 1` thì tín hiệu phát yêu cầu
> DMA luôn bằng 0"*. Phát biểu đúng phải là: *"khi đang rảnh mà `DoConfig = 1` thì
> không có yêu cầu nào được phát"*. Trong vận hành thực tế hai cách nói cho cùng
> kết quả, bởi lệnh cấu hình chỉ được xử lý lúc rảnh. Nhưng khi viết mô hình tham
> chiếu hoặc thuộc tính hình thức thì bắt buộc phải dùng phát biểu đúng, nếu không
> sẽ tạo ra thuộc tính sai.

**Bước 3 — Nạp thanh ghi cấu hình.** Tại cạnh lên đồng hồ, **bốn khối lệnh ghi
độc lập** được xét. Điểm quan trọng cần nhớ: đây là bốn câu điều kiện **riêng
biệt, không phải một chuỗi nếu–ngược lại–nếu**. Nghĩa là một lệnh cấu hình duy
nhất có thể kích hoạt **nhiều khối cùng lúc**, tuỳ theo nội dung nó mang. Chi tiết
từng khối thuộc về F3; ở đây chỉ cần biết bốn khối đó có điều kiện phụ khác nhau:

| Nhóm | Điều kiện phụ ngoài "đang rảnh và là lệnh cấu hình" | Nạp cái gì |
|---|---|---|
| 1 | Không có — luôn nạp | Bước nhảy bộ nhớ ngoài, mã hàm kích hoạt, bước pooling, kích thước cửa sổ pooling |
| 2 | 32 bit cao của `rs2` **khác** mã bỏ qua ghi `0xFFFFFFFF` | Hệ số tỉ lệ đầu ra |
| 3 | Bước pooling **hoặc** kích thước cửa sổ pooling khác 0 | Kích thước ảnh ra |
| 4 | Bước pooling khác 0 | Kích thước lưới pooling và hai giá trị đệm |

**Bước 4 — Máy trạng thái đứng yên.** Đây là chỗ dễ đọc nhầm nhất trong toàn bộ
khối. Nhánh xử lý ứng với tình huống này có **thân lệnh rỗng** — mở ra rồi đóng
lại ngay, không có câu lệnh nào bên trong. Nhìn qua rất dễ kết luận là "đoạn này
thừa, chẳng làm gì cả".

Nhưng tác dụng thật nằm ở chỗ khác: khi điều kiện này đúng, luồng thực thi **rơi
vào nhánh rỗng và do đó bỏ qua phép gán trạng thái ở nhánh kế tiếp**. Kết quả là
máy trạng thái giữ nguyên giá trị rảnh. Đây là cách viết nhánh "đứng yên" bằng
cách cố ý không làm gì cả — một lối viết thường gặp trong RTL sinh tự động.

Điều kiện của nhánh rỗng đó gồm ba trường hợp nối bằng phép hoặc:

```
đứng yên khi:   không có lệnh ở đầu hàng đợi
             HOẶC  lệnh đó là lệnh cấu hình
             HOẶC  chưa xin được ô theo dõi
```

> Một chi tiết thú vị về mặt logic: số hạng `DoConfig` trong biểu thức trên thực
> ra **dư thừa**. Bởi vì tín hiệu xin ô theo dõi đã bị chặn khi `DoConfig = 1`,
> nên số hạng thứ ba tự động đúng rồi. Dù vậy vẫn phải tính đây là một điểm sử
> dụng khi rà soát, và không nên xoá nó đi nếu không có lý do rõ ràng.

**Bước 5 — Nhả lệnh ngay.** Ở nhánh dành cho trạng thái rảnh, tín hiệu nhả lệnh
khỏi hàng đợi được tính bằng "có lệnh **và** là lệnh cấu hình". Cả hai vế đang
đúng, nên lệnh được nhả ngay trong chu kỳ này.

**Tổng kết năm bước:** lệnh cấu hình được tiêu thụ trọn vẹn trong **đúng một chu
kỳ**, chỉ để lại dấu vết ở các thanh ghi cấu hình. Nó không chạm vào máy trạng
thái, không chiếm ô theo dõi, không sinh yêu cầu DMA nào. Nhờ vậy một chuỗi nhiều
lệnh cấu hình liên tiếp chạy với tốc độ **một lệnh mỗi chu kỳ**, không có khoảng
trống nào.

**Một hệ quả ít người để ý: lệnh cấu hình không bao giờ báo hoàn tất.** Cổng báo
hoàn tất của khối được lấy thẳng từ khối theo dõi lệnh, mà khối theo dõi lại chỉ
được cấp ô khi lệnh **không phải** cấu hình. Vì lệnh cấu hình không bao giờ chiếm
ô nào, nó cũng **không bao giờ sinh ra sự kiện hoàn tất** — nó chỉ ghi thanh ghi
rồi lặng lẽ rời hàng đợi. Định danh lệnh đi kèm nó vì thế bị bỏ qua hoàn toàn.

> Đây là điểm bắt buộc phải nắm khi viết kịch bản kiểm chứng: **một testbench chờ
> tín hiệu hoàn tất cho lệnh cấu hình sẽ treo vĩnh viễn.** Chỉ lệnh mvout mới có
> báo hoàn tất.

### 3.6 Theo chân một lệnh mvout

> **[CHÈN HÌNH F2.3]** — *Theo chân một lệnh mvout — từ xin ô theo dõi tới pha thi hành*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **3**

Bây giờ đến trường hợp ngược lại: khối đang rảnh, lệnh đầu hàng đợi cho
`DoConfig = 0`.

**Bước 1 — Xin ô theo dõi.** Tín hiệu xin ô lên 1. Đây là bước phải làm trước, vì
mỗi lệnh mvout cần một ô để đếm số phản hồi trả về từ khối DMA, có đếm đủ thì mới
biết lúc nào lệnh xong mà báo về ROB.

**Bước 2 — Phát beat đầu tiên, nếu xin được ô.** Số hạng đầu của tín hiệu phát
yêu cầu DMA có thêm một nhân tử: "ô theo dõi đã sẵn sàng cấp". Nghĩa là khối chỉ
phát yêu cầu khi **chắc chắn đã có ô**. Nếu ô đang bị lệnh trước chiếm, không có
yêu cầu nào được phát và lệnh nằm yên tại đầu hàng đợi chờ tiếp.

> **Có một sự bất đối xứng cố ý giữa hai bước này**, và nó khá quan trọng khi đọc
> waveform:
>
> | Tín hiệu | Có xét tới bên kia không |
> |---|---|
> | Tín hiệu **xin ô theo dõi** | **Không** xét tới việc kênh DMA có sẵn sàng nhận hay chưa |
> | Tín hiệu **phát yêu cầu DMA** | **Có** xét tới việc ô theo dõi đã sẵn sàng chưa |
>
> Hệ quả: ô theo dõi vẫn được cấp ngay cả trong chu kỳ mà kênh DMA chưa nhận yêu
> cầu. Khi đó máy trạng thái chuyển sang một trạng thái chờ riêng để phát lại beat
> đầu tiên ở chu kỳ sau (xem F4). Không có nguy cơ cấp ô hai lần cho cùng một
> lệnh, bởi tín hiệu xin ô đã bị gác bởi điều kiện "đang rảnh", mà sau khi cấp ô
> thì máy trạng thái đã rời trạng thái rảnh rồi.

**Bước 3 — Rời trạng thái rảnh.** Vì `DoConfig = 0`, điều kiện "đứng yên" ở bước
4 mục trước không còn đúng, luồng rơi xuống nhánh gán và máy trạng thái chuyển
sang pha thi hành. Chi tiết chuyển sang trạng thái nào thuộc về F4.

**Bước 4 — Giữ lệnh lại, không nhả.** Ở nhánh trạng thái rảnh, tín hiệu nhả lệnh
được tính bằng "có lệnh **và** là lệnh cấu hình". Vế thứ hai đang sai, nên lệnh
**không** bị nhả khỏi hàng đợi.

Điều này là bắt buộc, không phải tuỳ chọn. Lý do: suốt quá trình thi hành, mọi
phép tính địa chỉ đều đọc thẳng `rs1` và `rs2` từ đầu hàng đợi, chứ khối **không
hề sao chép tham số vào thanh ghi riêng**. Nếu nhả lệnh sớm thì toàn bộ tham số
biến mất và các beat còn lại sẽ tính ra địa chỉ rác. Nói cách khác, hàng đợi đóng
luôn vai trò thanh ghi giữ lệnh trong suốt thời gian thi hành (xem F1).

**Bước 5 — Trong suốt pha thi hành.** Từ lúc này `DoConfig` không còn được đọc
nữa. Còn `dst_is_spad` thì được đọc lại ở **mỗi beat** để chọn công thức tính địa
chỉ đích.

> **Một quan sát về giao thức bắt tay.** Ở nhánh trạng thái rảnh, tín hiệu báo
> "sẵn sàng nhận lệnh từ hàng đợi" phụ thuộc **tổ hợp** vào tín hiệu "hàng đợi có
> lệnh". Về nguyên tắc, giao thức Decoupled khuyến nghị bên nhận **không** nên để
> tín hiệu sẵn sàng phụ thuộc vào tín hiệu hợp lệ của bên gửi, vì dễ tạo vòng tổ
> hợp.
>
> Ở đây không xảy ra khoá chết, bởi tín hiệu "có lệnh" của hàng đợi được sinh ra
> từ thanh ghi thuần (chỉ phụ thuộc con trỏ và cờ đầy) chứ không vòng ngược lại
> tín hiệu sẵn sàng. Tuy vậy đây vẫn là một đường tổ hợp có thật, cần lưu ý khi
> ghép module và khi viết testbench — **tuyệt đối không được lái tín hiệu "có
> lệnh" theo tín hiệu "sẵn sàng"**, làm vậy sẽ tạo vòng tổ hợp ngay lập tức.

### 3.7 Phân loại theo phần bù — và rủi ro đi kèm

> **[CHÈN HÌNH F2.4]** — *Phân loại theo phần bù và rủi ro đi kèm*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **4**

Đọc lại hai mục 3.5 và 3.6 sẽ nhận ra một điều: khối **không hề kiểm tra** xem
lệnh có phải mvout hợp lệ hay không. Nó chỉ hỏi đúng một câu — *"có phải cấu hình
không?"* — và nếu câu trả lời là không thì lập tức khởi động toàn bộ máy thi hành
mvout.

Đây là cách phân loại **theo phần bù**: chỉ một loại được nhận diện tường minh,
còn **mọi thứ còn lại** rơi vào loại kia.

```
                 funct = 0x00 VÀ rs1[1:0] = 2 ?
                               │
                   ┌───────────┴───────────┐
                  ĐÚNG                    SAI
                   │                       │
             lệnh cấu hình      mvout — TẤT CẢ phần còn lại
                                (kể cả lệnh không hợp lệ,
                                 kể cả lệnh của khối khác)
```

Cách làm này rất tiết kiệm phần cứng — chỉ tốn hai cổng so sánh cho cả khâu giải
mã. Nhưng nó đặt ra một **giả định ngầm**: tầng phía trên đã lọc sẵn và chỉ định
tuyến những lệnh thuộc nhóm store xuống khối này.

#### Vì sao một lệnh sai loại lại có thể tới được khối này?

**Trước hết, bên trong StoreController không có bất kỳ bộ lọc nào.** Cổng nhận
lệnh được nối thẳng vào cổng nạp của hàng đợi, và điều kiện nạp chỉ gồm đúng hai
vế:

```
nạp vào hàng đợi  =  (hàng đợi chưa đầy)  VÀ  (bên gửi báo có lệnh hợp lệ)
```

Không có `funct`, không có `rs1[1:0]`, không có phép kiểm tra tính hợp lệ nào.
Khối này **nhận mọi lệnh được trình tới, miễn là hàng đợi còn chỗ**.

Tín hiệu báo sẵn sàng nhận lệnh cũng vậy — nó bằng đúng "hàng đợi chưa đầy", thế
thôi. Nó **không xét loại lệnh, không xét máy trạng thái đang bận hay rảnh, cũng
không xét ô theo dõi còn trống hay không**. Nghĩa là khối vẫn tiếp tục nhận lệnh
mới ngay cả khi đang truyền dở một lệnh mvout rất dài.

**Vế còn lại là tầng trên có gửi lệnh sai loại xuống hay không.** Điều này không
kết luận được từ bên trong khối, vì logic định tuyến nằm ở tầng phát lệnh. Chỉ có
thể nêu hai kiểu thiết kế khả dĩ ở tầng đó:

| Kiểu thiết kế tầng trên | Hệ quả với StoreController |
|---|---|
| **A — Định tuyến theo mã loại:** tầng trên tự đọc `rs1[1:0]` và chỉ gửi lệnh cấu hình mang mã `10` xuống đây | **An toàn.** Phép kiểm tra `rs1[1:0] == 2` trở thành lớp phòng vệ thứ hai, gần như không bao giờ chạm tới |
| **B — Phát quảng bá:** mọi lệnh `funct = 0` được gửi tới cả ba khối, mỗi khối tự lọc lấy phần của mình | **Hỏng nặng.** Mỗi lệnh cấu hình của khối khác khi tới đây sẽ cho `DoConfig = 0` và bị thi hành thành một lệnh mvout rác |

Nói cách khác, **thiết kế hiện tại chỉ đúng nếu tầng trên thuộc kiểu A** — một
giả định ngầm không được ghi lại ở đâu trong phần cứng.

Và ngay cả khi tầng trên thuộc kiểu A, tình huống lệnh sai loại vẫn có thể xảy ra
qua ba đường:

| # | Trường hợp | Mô tả |
|---|---|---|
| 1 | Lỗi phần mềm | Thư viện hoặc trình biên dịch điền sai hằng số mã loại, ví dụ sao chép nhầm mẫu mã hoá của lệnh cấu hình bên đường load |
| 2 | Mở rộng về sau | Thêm một loại lệnh cấu hình mới với mã khác, nhưng quên cập nhật đường định tuyến |
| 3 | Kiểm chứng thiết kế | Kịch bản kích thích âm cố tình bơm lệnh sai trong quá trình DV |

**Hậu quả cụ thể** khi tình huống xảy ra: `DoConfig = 0`, lệnh đi trọn vẹn theo
năm bước ở mục 3.6, sinh ra cả một chuỗi yêu cầu DMA với các tham số được bóc theo
bản đồ bit của lệnh mvout — trong khi phần mềm lại điền chúng theo bản đồ bit của
lệnh cấu hình. Địa chỉ, số hàng, số cột đều là giá trị vô nghĩa. Mức độ nguy hiểm
của việc này sẽ rõ hơn sau khi xem hai bản đồ bit ở mục 3.9.

**Một chi tiết cho thấy người thiết kế đã lường trước tình huống này.** Trong khối
có một assertion mang thông điệp *"assert(config_norm_rs1.cmd_type ===
config_mvout_rs1.cmd_type)"* — ý đồ ban đầu đúng là kiểm tra trường mã loại. Nhưng
điều kiện thực tế được sinh ra lại đi **so sánh `rs1[1:0]` với chính nó**, nên nó
vĩnh viễn không bao giờ đúng và assertion không bao giờ kích hoạt. **Lớp bảo vệ đã
được dự định nhưng trên thực tế không tồn tại** (chi tiết ở F7).

### 3.8 Nhánh scratchpad — ba khác biệt và một tổ hợp hỏng

> **[CHÈN HÌNH F2.5]** — *Nhánh scratchpad: ba khác biệt và một tổ hợp hỏng*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **5**

Mục 3.3 đã nêu `dst_is_spad` chỉ ảnh hưởng tới địa chỉ đích. Mục này đi sâu vào
đúng chỗ ảnh hưởng đó.

#### 3.8.1 Vị trí trong cây ưu tiên

> **[CHÈN HÌNH F2.6]** — *Sơ đồ: vị trí của `dst_is_spad` trong cây ưu tiên chọn địa chỉ đích*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **6**

Địa chỉ đích được chọn qua một cây quyết định hai tầng, và `dst_is_spad` nằm ở
**tầng ngoài cùng**:

```
                         dst_is_spad ?
                               │
                     ┌─────────┴───────────┐
                    ĐÚNG                  SAI
                     │                     │
                  NHÁNH A     đang pooling hoặc quét 1-D ?
                                           │
                                   ┌───────┴─────────┐
                                  ĐÚNG              SAI
                                   │                 │
                                NHÁNH B           NHÁNH C
```

Công thức của ba nhánh, viết bằng đúng tên tín hiệu RTL (thanh ghi và bộ đếm nêu
ở mục 2 phần đầu tài liệu):

| Nhánh | Khi nào được chọn | Công thức địa chỉ đích (tên tín hiệu RTL) |
|---|---|---|
| **A** | `funct = 0x17` (`dst_is_spad = 1`) | `rs1[31:0]  +  row_counter × rs1[63:32]` |
| **B** | Không phải `0x17`, và `pool_stride ≠ 0` hoặc `mvout_1d_enabled = 1` | `rs1[39:0]  +  (porow_counter × pool_out_dim + pocol_counter) × stride` |
| **C** | Không phải `0x17`, quét tuyến tính thường | `rs1[39:0]  +  row_counter × stride` |

`row_counter`, `porow_counter`, `pocol_counter` là các bộ đếm quét (`reg`);
`pool_out_dim` và `stride` là thanh ghi cấu hình nạp từ lệnh CONFIG trước đó
(xem F3); `mvout_1d_enabled = (pool_size ≠ 0) & (pool_stride = 0)`.

Thứ tự này có một hệ quả quan trọng: **khi `funct = 0x17` thì nhánh B và C không
bao giờ được chọn**, bất kể cấu hình pooling đang bật hay tắt. Tín hiệu
`dst_is_spad` **đè lên** mọi lựa chọn chế độ quét ở phần tính địa chỉ đích. Ghi
nhớ điều này, vì nó chính là nguyên nhân của vấn đề ở mục 3.8.3.

#### 3.8.2 Ba khác biệt giữa nhánh A và nhánh C

> **Địa chỉ nền là gì?** Là điểm khởi đầu của vùng bộ nhớ mà lệnh muốn ghi tới —
> một con số phần mềm điền sẵn trong `rs1`, giữ cố định suốt cả lệnh. Để tính địa
> chỉ của **từng beat**, phần cứng lấy địa chỉ nền này rồi **cộng thêm** một độ
> lệch tăng dần theo beat (bộ đếm nhân với bước nhảy — xem công thức ở mục 3.8.1).
> Nói ngắn gọn: "nền" là điểm xuất phát, các beat sau đó chỉ trôi dần ra xa điểm
> đó theo một quy luật cố định.

| Hạng mục | Nhánh A (`funct = 0x17`) | Nhánh C (mvout thường) |
|---|---|---|
| Địa chỉ nền | `rs1[31:0]` — **32 bit** | `rs1[39:0]` — **40 bit** |
| Nguồn bước nhảy | `rs1[63:32]` — lấy **từ chính lệnh** | Thanh ghi `stride` — nạp bởi lệnh cấu hình trước đó |
| Có cần lệnh cấu hình đi trước không | **Không** | **Có** |

**a) Địa chỉ nền hẹp hơn tám bit.** Nhánh A chỉ lấy 32 bit thấp của `rs1` rồi
chèn tám số 0 vào phần cao, nghĩa là tám bit cao của địa chỉ 40 bit luôn bằng 0.
Lệnh `funct = 0x17` vì thế **chỉ trỏ được vào vùng địa chỉ 32 bit thấp**, trong
khi mvout thường trỏ được toàn bộ 40 bit.

**b) Bước nhảy nằm ngay trong lệnh.** Nhánh A lấy bước nhảy từ 32 bit cao của
`rs1`, nên lệnh này **tự chứa đủ mọi tham số địa chỉ** và không cần một lệnh cấu
hình đi trước. Đây là khác biệt về mặt sử dụng đáng chú ý nhất: mvout thường luôn
phải có một lệnh cấu hình nạp `stride` trước đó, còn `funct = 0x17` thì không.

**c) Hai trường bit chồng lấn nhau — đây là chỗ dễ mắc lỗi nhất.** Vì nhánh A đọc
32 bit thấp còn nhánh C đọc 40 bit thấp, tám bit ở giữa mang **hai ý nghĩa hoàn
toàn khác nhau** tuỳ nhánh:

> **[CHÈN HÌNH F2.7]** — *Sơ đồ trường bit: vùng `rs1[39:32]` chồng lấn giữa hai nhánh*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **7**

```
             ┌──────────────────────┬────────────┬──────────────────────┐
   Lát bit   │        63 : 40       │   39 : 32  │        31 : 0        │
             ├──────────────────────┴────────────┼──────────────────────┤
   Nhánh A   │        bước nhảy  (rs1[63:32])    │   địa chỉ nền        │
             ├──────────────────────┬────────────┴──────────────────────┤
   Nhánh C   │    (không tham gia)  │        địa chỉ nền  (rs1[39:0])   │
             └──────────────────────┴───────────────────────────────────┘
```

Đọc theo bảng cho rõ:

| Lát bit | Ý nghĩa ở nhánh A | Ý nghĩa ở nhánh C |
|---|---|---|
| `rs1[31:0]` | Địa chỉ nền | Phần thấp của địa chỉ nền |
| `rs1[39:32]` | **Phần thấp của bước nhảy** | **Phần cao của địa chỉ nền** |
| `rs1[63:40]` | Phần cao của bước nhảy | Không tham gia tính địa chỉ đích |

Hệ quả thực tế: cùng một giá trị `rs1` mà đưa cho hai nhánh sẽ cho ra hai địa chỉ
nền hoàn toàn khác nhau, lệch nhau đúng bằng giá trị của tám bit `rs1[39:32]` dịch
trái 32 vị trí. Khi viết mô hình tham chiếu, đây là chỗ rất dễ mắc lỗi vì hai
nhánh trông giống nhau tới mức người viết dễ dùng chung một hàm tính địa chỉ.

#### 3.8.3 Tổ hợp `funct = 0x17` kèm pooling — một tổ hợp hỏng

Đây là hệ quả trực tiếp của thứ tự ưu tiên ở mục 3.8.1, và là điểm cần cảnh báo rõ
nhất trong toàn bộ F2.

Nhánh A tính địa chỉ dựa trên **bộ đếm hàng**. Nhưng bộ đếm hàng chỉ được cập nhật
khi **không** ở chế độ pooling — điều kiện cập nhật của nó có kèm một số hạng "bước
pooling bằng 0". Vì vậy khi bước pooling khác 0, chuyện xảy ra như sau:

| Thành phần | Hành vi |
|---|---|
| Máy trạng thái | Vào pha quét pooling **bình thường** (F4) |
| Số beat sinh ra | Vẫn đúng theo công thức pooling (F5) |
| Địa chỉ **nguồn** | Vẫn quét đúng theo lưới pooling |
| Bộ đếm hàng | **Đóng băng ở 0 suốt cả lệnh** |
| Địa chỉ **đích** | `rs1[31:0] + 0 × rs1[63:32]` = **hằng số** |

Kết quả: **toàn bộ các beat của lệnh đều ghi vào cùng một địa chỉ đích duy nhất.**
Đường đọc vẫn hoàn toàn đúng, chỉ có đường ghi hỏng — các beat ghi đè lên nhau và
cuối cùng chỉ còn lại dữ liệu của beat sau chót.

Điều làm tổ hợp này nguy hiểm là nó **rất khó phát hiện**:

| Vì sao khó phát hiện | Giải thích |
|---|---|
| Không có tín hiệu lỗi nào | Lệnh chạy trót lọt, sinh đủ beat, báo hoàn tất về ROB bình thường |
| Không có assertion nào chặn | Hai assertion đang hoạt động trong khối chỉ kiểm tra điều kiện liên quan tới số mảnh lớn hơn 1, hoàn toàn không liên quan tới `dst_is_spad` |
| Lệnh có thể **vô tình** rơi vào tổ hợp này | Bước pooling là **thanh ghi dính** — nó giữ nguyên giá trị cho tới khi có lệnh cấu hình khác ghi đè. Một lệnh `funct = 0x17` phát sau một lệnh cấu hình từng bật pooling sẽ **kế thừa** trạng thái pooling đó, dù bản thân nó không khai báo gì về pooling |

Khuyến nghị khi sử dụng: trước khi phát lệnh `funct = 0x17`, phần mềm nên phát một
lệnh cấu hình đặt bước pooling về 0, trừ khi chắc chắn trạng thái pooling hiện tại
đang tắt.

### 3.9 Cùng một thanh ghi, hai cách đọc — bản đồ trường bit

Phần này trả lời câu hỏi thực tế nhất: sau khi phân loại xong, khối bóc tham số ra
từ đâu?

Câu trả lời ngắn gọn: **bóc trực tiếp từ `rs1` và `rs2` bằng logic tổ hợp**, không
qua thanh ghi trung gian nào, không tốn chu kỳ nào. Nhưng — và đây mới là điều
quan trọng — **cùng một lát bit lại mang ý nghĩa hoàn toàn khác nhau** tuỳ theo
lệnh là cấu hình hay mvout. Đây chính là lý do việc phân loại ở các mục trước quan
trọng đến vậy.

#### a) Khi là lệnh cấu hình

| # | Lát bit | Dùng làm | Ghi chú |
|---|---|---|---|
| 1 | `rs1[1:0]` | Mã loại cấu hình | Bắt buộc bằng `0b10`, nếu không thì lệnh không được coi là cấu hình |
| 2 | `rs1[3:2]` | Mã hàm kích hoạt | Gửi kèm mỗi yêu cầu DMA |
| 3 | `rs1[5:4]` | Bước pooling | Khác 0 nghĩa là bật chế độ pooling |
| 4 | `rs1[7:6]` | Kích thước cửa sổ pooling | |
| 5 | `rs1[9:8]` | Đệm phía trên | Chỉ nạp khi bước pooling khác 0 |
| 6 | `rs1[11:10]` | Đệm phía trái | Chỉ nạp khi bước pooling khác 0 |
| 7 | `rs1[19:12]` | **Không được dùng** | Phần cứng bỏ qua hoàn toàn |
| 8 | `rs1[23:20]` | 4 bit cao của hệ số tỉ lệ | Ghép với `rs2[63:32]` thành giá trị 36 bit |
| 9 | `rs1[31:24]` | Chiều ảnh ra | Chỉ nạp khi có bật pooling hoặc có đặt cửa sổ |
| 10 | `rs1[39:32]` | Số hàng lưới pooling | Chỉ nạp khi bước pooling khác 0 |
| 11 | `rs1[47:40]` | Số cột lưới pooling | Chỉ nạp khi bước pooling khác 0 |
| 12 | `rs1[55:48]` | Số hàng ảnh ra | Chỉ nạp khi có bật pooling hoặc có đặt cửa sổ |
| 13 | `rs1[63:56]` | Số cột ảnh ra | Chỉ nạp khi có bật pooling hoặc có đặt cửa sổ |
| 14 | `rs2[31:0]` | Bước nhảy giữa hai hàng liên tiếp trong bộ nhớ ngoài | Luôn nạp |
| 15 | `rs2[63:32]` | 32 bit thấp của hệ số tỉ lệ, **đồng thời là ô chứa mã bỏ qua ghi** | Điền `0xFFFFFFFF` vào đây thì hệ số tỉ lệ **không** được cập nhật — đây là cách phát lệnh cấu hình mà vẫn giữ nguyên hệ số cũ |

#### b) Khi là lệnh mvout

| # | Lát bit | Dùng làm | Ghi chú |
|---|---|---|---|
| 1 | `rs1[39:0]` | Địa chỉ nền trong bộ nhớ ngoài | Dùng cho nhánh thường và nhánh pooling |
| 2 | `rs1[31:0]` | Địa chỉ nền | **Chỉ** khi `funct = 0x17` |
| 3 | `rs1[63:32]` | Bước nhảy | **Chỉ** khi `funct = 0x17` |
| 4 | `rs2[12:0]` | Địa chỉ nền trong bộ nhớ cục bộ | Điểm bắt đầu của vùng dữ liệu cần đọc ra |
| 5 | `rs2[13]` | Bit đánh dấu địa chỉ rác | Bị ép lên 1 khi pooling chạm ra ngoài biên |
| 6 | `rs2[25:14]` | Trường đệm của địa chỉ cục bộ | Truyền nguyên vẹn ra ngoài, khối không xử lý gì |
| 7 | `rs2[28:26]` | **Không được dùng** | Xem lưu ý bên dưới |
| 8 | `rs2[29]` | Cờ đọc trọn hàng của bộ tích luỹ | Bị ép lên 1 khi pooling chạm ra ngoài biên |
| 9 | `rs2[30]` | Cờ gộp thay vì ghi đè | Bị ép lên 1 khi pooling chạm ra ngoài biên |
| 10 | `rs2[31]` | Cờ báo địa chỉ thuộc bộ tích luỹ | Bị ép lên 1 khi pooling chạm ra ngoài biên |
| 11 | `rs2[38:32]` | Số cột cần chuyển | Từ đây tính ra số mảnh — xem ghi chú dưới bảng |
| 12 | `rs2[47:39]` | **Không được dùng** | |
| 13 | `rs2[53:48]` | Số hàng cần chuyển | |
| 14 | `rs2[63:54]` | **Không được dùng** | |

#### c) Ba điều cần rút ra từ hai bảng trên

**Thứ nhất — mức độ chồng lấn rất cao.** Đặt hai bảng cạnh nhau sẽ thấy hầu như
không lát bit nào giữ nguyên ý nghĩa. Ví dụ:

| Lát bit | Ý nghĩa ở lệnh cấu hình | Ý nghĩa ở lệnh mvout tới scratchpad |
|---|---|---|
| `rs1[63:56]` | Số cột ảnh ra | Phần cao nhất của bước nhảy |
| `rs1[39:32]` | Số hàng lưới pooling | Phần thấp của bước nhảy |
| `rs2[63:32]` | Hệ số tỉ lệ, hoặc mã bỏ qua ghi | Không được dùng |

Cùng một lát bit, hai ý nghĩa chẳng liên quan gì nhau. Đây chính là lý do một lệnh
bị phân loại sai không phải "chạy sai một chút" mà sinh ra tham số **hoàn toàn vô
nghĩa** — như đã cảnh báo ở mục 3.7.

**Thứ hai — số mảnh không nằm sẵn trong lệnh.** Lệnh chỉ mang số cột. Số mảnh được
khối tự tính ra bằng phép chia và phép lấy dư:

```
số_mảnh  =  ⌈ số_cột / 32 ⌉
```

Tức là lấy số cột chia cho 32, nếu còn dư thì cộng thêm 1. Con số 32 ở đây là số
phần tử tối đa mà một beat DMA chuyển được. Cách sử dụng số mảnh này thuộc về F5.

**Thứ ba — lát `rs2[28:26]` là điểm khác biệt so với LoadController.** Ở
LoadController lát này mang một trường điều khiển chuẩn hoá, nhưng ở
StoreController nó **không hề được tham chiếu tới**. Cần lưu ý điểm này khi tái sử
dụng testbench hoặc mô hình tham chiếu giữa hai khối, vì đây là loại khác biệt rất
dễ bị bỏ sót.

---

## 4. Sơ đồ khối hoạt động

### 4.1 Quy ước hình vẽ

| Hình | Ý nghĩa |
|---|---|
| Bo tròn hai đầu, nền xám nhạt | Điểm bắt đầu / điểm kết thúc |
| Chữ nhật, nền trắng | Một hành động, một phép xử lý |
| Hình thoi, nền trắng | Một điều kiện rẽ nhánh |
| Hình bình hành, nền trắng | Dữ liệu vào / dữ liệu ra |
| Chữ nhật có cạnh kép, nền xám nhạt | Tiến trình con, được mô tả chi tiết ở chức năng khác |
| Elipse, nền xám | Điểm nối, điểm quay lại |
| Chữ nhật nét đứt | Ghi chú bổ sung |

### 4.2 Danh mục sơ đồ

Chức năng F2 có **bảy sơ đồ**, nằm trong cùng một file
`F2_GiaiMaVaPhanLoaiLenh.drawio` dưới dạng bảy sheet.

| Hình | Sheet | Nội dung | Mục mô tả | Số khối |
|---|---|---|---|---|
| **F2.1** | 1 | Giải mã và phân loại lệnh — luồng tổng quát | 3.1 – 3.3 | 13 |
| **F2.2** | 2 | Theo chân một lệnh cấu hình | **3.5** | 12 |
| **F2.3** | 3 | Theo chân một lệnh mvout | **3.6** | 14 |
| **F2.4** | 4 | Phân loại theo phần bù và rủi ro đi kèm | **3.7** | 13 |
| **F2.5** | 5 | Nhánh scratchpad: ba khác biệt và một tổ hợp hỏng | **3.8** | 13 |
| **F2.6** | 6 | Vị trí của `dst_is_spad` trong cây ưu tiên chọn địa chỉ đích | **3.8.1** | 8 |
| **F2.7** | 7 | Trường bit chồng lấn giữa nhánh A và nhánh C | **3.8.2c** | 13 |

Sơ đồ F2.1 đặt ở đây vì nó mô tả toàn bộ chức năng; sáu sơ đồ còn lại được đặt
ngay tại tiểu mục tương ứng ở mục 3, nơi người đọc cần tới chúng.

> **[CHÈN HÌNH F2.1]** — *Sơ đồ hoạt động F2: Giải mã và phân loại lệnh*
>
> File nguồn draw.io: `F2_GiaiMaVaPhanLoaiLenh.drawio`, sheet **1**

### 4.3 Đối chiếu sơ đồ F2.1 với phần mô tả

Sơ đồ mô tả **đường đi của một lệnh qua khâu phân loại**, từ lúc lệnh xuất hiện ở
đầu hàng đợi cho tới lúc nó rẽ vào một trong hai số phận. Bảng dưới ánh xạ từng
khối trên sơ đồ sang tiểu mục mô tả tương ứng.

| Thứ tự trên sơ đồ | Khối | Hình | Mục mô tả |
|---|---|---|---|
| 1 | BẮT ĐẦU | Bo tròn | — |
| 2 | Đọc ở đầu hàng đợi: `funct`, `rs1[1:0]` | Hình bình hành | **3.1** |
| 3 | `funct = 0x00` và `rs1[1:0] = 2` ? | Thoi | **3.2** |
| 4 | Lệnh CẤU HÌNH (`DoConfig = 1`) | Chữ nhật | **3.2** |
| 5 | Nạp thanh ghi cấu hình (F3) | Tiến trình con | **3.5** (bước 3) |
| 6 | ↺ IDLE | Elipse | **3.5** (bước 4 và 5) |
| 7 | `funct = 0x17` ? | Thoi | **3.3** |
| 8 | MVOUT → scratchpad (`dst_is_spad = 1`) | Chữ nhật | **3.3**, **3.8** |
| 9 | MVOUT → bộ nhớ ngoài (`dst_is_spad = 0`) | Chữ nhật | **3.3**, **3.8** |
| 10 | Bóc tham số từ `rs1`/`rs2` | Chữ nhật | **3.9** |
| 11 | Khởi động chuỗi yêu cầu DMA (F4, F5) | Tiến trình con | **3.6** (bước 1–3) |
| 12 | → Thi hành lệnh | Bo tròn | **3.6** |
| 13 | Ghi chú nét đứt | Ghi chú | **3.1**, **3.7**, **3.8.2** |

**Hai tiểu mục không có khối tương ứng trên sơ đồ**, vì chúng mô tả tính chất chứ
không phải một bước trong luồng:

| Tiểu mục | Nội dung | Vì sao không vẽ |
|---|---|---|
| 3.4 | Thời điểm hai câu trả lời được tra cứu | Nói về **khi nào** kết quả được đọc, không phải một bước rẽ nhánh. Sơ đồ luồng không biểu diễn được trục thời gian này |
| 3.8.3 | Tổ hợp `funct = 0x17` kèm pooling bị hỏng | Là một **tình huống sai** nằm ngoài luồng vận hành đúng; đưa vào sơ đồ sẽ làm rối nhánh chính |

> **Một điểm cần diễn giải khi đọc sơ đồ.** Hai khối số 10 và 11 được vẽ nối tiếp
> nhau, nhưng trong phần cứng chúng **không xảy ra tuần tự**. Việc bóc tham số là
> logic tổ hợp thuần, diễn ra đồng thời với việc phát yêu cầu DMA, trong cùng một
> chu kỳ. Thứ tự trên sơ đồ chỉ phản ánh quan hệ phụ thuộc dữ liệu — phải có tham
> số thì mới tính được nội dung yêu cầu — chứ không phải hai chu kỳ khác nhau.

---

## 5. Bảng tín hiệu liên quan

Bảng này chỉ liệt kê những tín hiệu mà F2 trực tiếp sinh ra hoặc trực tiếp đọc.
Cột "Loại" phân biệt tín hiệu chạy ra ngoài khối với tín hiệu chỉ tồn tại bên
trong.

| # | Tín hiệu | Loại | Độ rộng | Ý nghĩa |
|---|---|---|---|---|
| 1 | Trường `funct` của lệnh đầu hàng đợi | Dây nội bộ | 7 | Mã chức năng của lệnh. **Đầu vào duy nhất** của khâu giải mã |
| 2 | Toán hạng `rs1` của lệnh đầu hàng đợi | Dây nội bộ | 64 | Chứa mã loại cấu hình và phần lớn tham số |
| 3 | Toán hạng `rs2` của lệnh đầu hàng đợi | Dây nội bộ | 64 | Chứa địa chỉ cục bộ, kích thước và các cờ |
| 4 | Tín hiệu báo có lệnh ở đầu hàng đợi | Dây nội bộ | 1 | Bằng 1 khi hàng đợi không rỗng. Khi bằng 0 thì hai kết quả phân loại không có ý nghĩa |
| 5 | `DoConfig` | Dây tổ hợp | 1 | **Kết quả phân loại thứ nhất**: lệnh này là lệnh cấu hình của đường store |
| 6 | `dst_is_spad` | Dây tổ hợp | 1 | **Kết quả phân loại thứ hai**: đích của dữ liệu là bộ nhớ cục bộ |
| 7 | Phần dư của phép chia số cột cho 32 | Dây tổ hợp | 7 | Kết quả trung gian, dùng để làm tròn lên khi tính số mảnh |
| 8 | Số mảnh | Dây tổ hợp | 7 | Bằng `⌈số_cột / 32⌉`. Quyết định một hàng bị tách thành bao nhiêu beat |
| 9 | Bit đích gửi kèm yêu cầu DMA | Cổng ra | 1 | Bằng đúng `dst_is_spad`, không qua xử lý gì thêm |

---

## 6. Điểm cần lưu ý

| # | Nội dung | Ảnh hưởng |
|---|---|---|
| 1 | **Phân loại theo phần bù:** mọi lệnh **không phải** cấu hình đều được thi hành như mvout | Một lệnh sai định tuyến sẽ bị thi hành chứ không bị từ chối. Tính đúng đắn phụ thuộc hoàn toàn vào tầng định tuyến phía trên |
| 2 | Lệnh có `funct = 0x00` nhưng `rs1[1:0] ≠ 2` sẽ bị coi là lệnh mvout | Đây là hệ quả trực tiếp của điểm 1, nhưng nguy hiểm hơn vì lệnh trông rất giống lệnh cấu hình, người rà soát dễ bỏ qua |
| 3 | Assertion kiểm tra mã loại **không bao giờ kích hoạt**, vì điều kiện của nó đi so sánh `rs1[1:0]` với chính nó | Không có lưới an toàn nào cho hai điểm trên. Chi tiết ở F7 |
| 4 | Toàn bộ F2 là logic tổ hợp, không có thanh ghi nào | Kết quả phân loại thay đổi ngay lập tức khi lệnh đầu hàng đợi đổi. Đây là lý do lệnh **bắt buộc** phải được giữ nguyên tại đầu hàng đợi trong suốt quá trình thi hành (xem F1) |
| 5 | Lệnh cấu hình **không bao giờ** báo hoàn tất về ROB | Testbench chờ tín hiệu hoàn tất cho lệnh cấu hình sẽ treo vĩnh viễn |
| 6 | Tổ hợp `funct = 0x17` kèm pooling cho địa chỉ đích **không đổi** ở mọi beat | Toàn bộ dữ liệu ghi đè lên nhau. Không có assertion nào chặn, và trạng thái pooling có thể bị kế thừa từ lệnh cấu hình trước đó |
| 7 | Lát `rs2[28:26]` không được dùng ở StoreController, khác với LoadController | Khi tái sử dụng testbench hoặc tài liệu của LoadController cần loại bỏ trường này |
| 8 | Các lát `rs1[19:12]`, `rs2[47:39]`, `rs2[63:54]` không được dùng | Có thể tận dụng làm bit dự phòng cho mở rộng về sau, nhưng phần cứng hiện tại bỏ qua hoàn toàn |

---

## 7. Phụ lục — bảng tra nhanh các biểu thức

Phụ lục này gom lại toàn bộ biểu thức mà F2 sinh ra hoặc tham gia, viết dưới dạng
dễ đọc. Mục đích là để người viết mô hình tham chiếu hoặc thuộc tính hình thức có
thể tra cứu nhanh mà không phải đọc lại phần mô tả.

**A. Hai biểu thức phân loại**

```
DoConfig     =  (funct == 0x00)  VÀ  (rs1[1:0] == 0b10)
dst_is_spad  =  (funct == 0x17)
```

**B. Tín hiệu xin ô theo dõi**

```
xin_ô  =  đang_rảnh  VÀ  có_lệnh  VÀ  KHÔNG DoConfig
```

Lưu ý: biểu thức này **không** có nhân tử liên quan tới kênh DMA.

**C. Tín hiệu phát yêu cầu DMA** — phép hoặc của bốn số hạng, mỗi số hạng ứng với
một trạng thái:

```
phát_DMA  =  ( đang_rảnh VÀ có_lệnh VÀ KHÔNG DoConfig VÀ ô_theo_dõi_sẵn_sàng )
          HOẶC ( trạng_thái == 01 )
          HOẶC ( trạng_thái == 10  VÀ  (bộ_đếm_mảnh ≠ 0 HOẶC bộ_đếm_hàng ≠ 0) )
          HOẶC ( trạng_thái == 11  VÀ  (bất kỳ bộ đếm pooling nào ≠ 0) )
```

`DoConfig` **chỉ xuất hiện ở số hạng thứ nhất** — đây là điểm đã nhấn mạnh ở mục
3.5.

**D. Tín hiệu nhả lệnh khỏi hàng đợi**

```
nhả_lệnh  =  đang_rảnh  ?  ( có_lệnh VÀ DoConfig )
                        :  ( điều kiện kết thúc lệnh — xem F4 )
```

**E. Điều kiện giữ nguyên trạng thái rảnh**

```
đứng_yên  =  KHÔNG có_lệnh  HOẶC  DoConfig  HOẶC  KHÔNG (xin được ô theo dõi)
```

**F. Địa chỉ đích**

```
địa_chỉ_đích =
    dst_is_spad
      ?  rs1[31:0] + bộ_đếm_hàng × rs1[63:32]                              (nhánh A)
      :  (bước_pooling ≠ 0 HOẶC quét_1D)
           ?  rs1[39:0] + (hàng_ra × chiều_ảnh_ra + cột_ra) × stride       (nhánh B)
           :  rs1[39:0] + bộ_đếm_hàng × stride                            (nhánh C)

trong đó:   quét_1D  =  (cửa_sổ_pooling ≠ 0)  VÀ  (bước_pooling == 0)
```

**G. Số mảnh**

```
số_mảnh  =  (số_cột / 32)  +  ( (số_cột mod 32) ≠ 0 ? 1 : 0 )     tức là  ⌈số_cột / 32⌉
```

**H. Điều kiện nạp bốn nhóm thanh ghi cấu hình** — tất cả đều có chung tiền tố
`đang_rảnh VÀ có_lệnh VÀ DoConfig`:

| Nhóm | Điều kiện phụ thêm |
|---|---|
| 1 | (không có) |
| 2 | `rs2[63:32] ≠ 0xFFFFFFFF` |
| 3 | `rs1[5:4] ≠ 0` **hoặc** `rs1[7:6] ≠ 0` |
| 4 | `rs1[5:4] ≠ 0` |
