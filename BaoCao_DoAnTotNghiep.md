# BÁO CÁO ĐỒ ÁN TỐT NGHIỆP

## KHẢO SÁT NGUYÊN LÝ BỘ ĐIỀU KHIỂN XE ĐẠP ĐIỆN DÙNG ĐỘNG CƠ BLDC CÓ CẢM BIẾN HALL: XÂY DỰNG NGUYÊN MẪU VỚI MODULE SNR8503M VÀ TESTBOARD NỬA CẦU MOSFET TỰ THIẾT KẾ

[TODO: thay bằng tên đề tài chính thức theo quyết định giao đề tài]

| Thông tin | Nội dung |
|---|---|
| Sinh viên thực hiện | [TODO: họ và tên, MSSV, lớp] |
| Giảng viên hướng dẫn | [TODO: học hàm, học vị, họ và tên] |
| Khoa / Bộ môn | [TODO] |
| Trường | [TODO] |
| Thời gian thực hiện | [TODO: từ ngày … đến ngày …] |

---

### Tóm tắt

Đồ án xây dựng một **nguyên mẫu (prototype)** nhằm khảo sát nguyên lý hoạt động của bộ điều khiển xe đạp điện (e-bike controller) dùng động cơ một chiều không chổi than (BLDC) **có cảm biến Hall**, gắn trong moay-ơ bánh xe. Ba cảm biến Hall của động cơ cho biết vị trí rotor, và các pha được chuyển mạch theo phương pháp sáu bước dựa trên mã Hall. Nguyên mẫu **chưa phải là một bộ điều khiển hoàn chỉnh**: chưa được đóng hộp, chưa được thử trên đường, chưa có đo dòng và đo điện áp pin trong phiên bản hiện tại, và mọi thử nghiệm đều được thực hiện khi bánh xe được nâng khỏi mặt đất.

Việc khảo sát được tổ chức theo hai hệ thống, đi từ đơn giản đến phức tạp:

* **Hệ thống A** dùng module điều khiển động cơ thương mại SNR8503M (6–80 V, 20 A, có cảm biến Hall). Board phát triển STM32F407ZGT6 chạy firmware của đồ án (FreeRTOS, LVGL) đóng vai trò "lớp điều khiển": đọc tay ga, xử lý an toàn (phanh, kích hoạt đầu ra, giám sát lỗi), giới hạn tốc độ theo bảng hiệu chuẩn, hiển thị trên LCD và giao tiếp Wi-Fi qua ESP8266. Lệnh tốc độ được gửi tới module dưới dạng PWM qua một testboard nhỏ cắm vào header P11. Hệ thống A đã hoạt động: bánh xe quay theo tay ga và tốc độ được giới hạn theo giá trị đặt.
* **Hệ thống B** là testboard lớn tự thiết kế gồm vi điều khiển STM32F103C8T6, ba driver nửa cầu IR2104 và sáu MOSFET IRFB4115, nhằm để vi điều khiển tự đọc cảm biến Hall và tự chuyển mạch các pha. Testboard đã được hàn hoàn chỉnh nhưng khi cấp điện **bánh xe chưa quay**; hệ thống này đang trong quá trình phát triển và gỡ lỗi.

Báo cáo trình bày cơ sở lý thuyết, phân tích và thiết kế, quá trình hiện thực của cả hai hệ thống, và chỉ trình bày kết quả kiểm thử của Hệ thống A.

---

### Danh mục từ viết tắt

| Viết tắt | Tiếng Anh | Diễn giải |
|---|---|---|
| ADC | Analog-to-Digital Converter | Bộ chuyển đổi tương tự – số |
| BEMF | Back Electromotive Force | Sức phản điện động |
| BLDC | Brushless DC motor | Động cơ một chiều không chổi than |
| CRC | Cyclic Redundancy Check | Mã kiểm tra dư vòng |
| DMA | Direct Memory Access | Truy cập bộ nhớ trực tiếp |
| EEPROM | Electrically Erasable PROM | Bộ nhớ không mất dữ liệu, ghi/xóa bằng điện |
| EXTI | External Interrupt | Ngắt ngoài của STM32 |
| FG | Frequency Generator (speed feedback) | Tín hiệu phản hồi tốc độ dạng xung |
| FSM | Finite State Machine | Máy trạng thái hữu hạn |
| FSMC | Flexible Static Memory Controller | Bộ điều khiển bộ nhớ tĩnh (LCD, SRAM ngoài) |
| HMI | Human–Machine Interface | Giao diện người – máy |
| ISR | Interrupt Service Routine | Chương trình phục vụ ngắt |
| IWDG | Independent Watchdog | Bộ giám sát độc lập của STM32 |
| LCD | Liquid Crystal Display | Màn hình tinh thể lỏng |
| MCU | Microcontroller Unit | Vi điều khiển |
| MOSFET | Metal–Oxide–Semiconductor FET | Transistor trường công suất |
| PWM | Pulse Width Modulation | Điều chế độ rộng xung |
| RTOS | Real-Time Operating System | Hệ điều hành thời gian thực |
| SSE | Server-Sent Events | Cơ chế đẩy sự kiện từ máy chủ web tới trình duyệt |
| SWD | Serial Wire Debug | Giao diện nạp/gỡ lỗi của ARM |
| TVS | Transient Voltage Suppressor | Diode triệt quá áp quá độ |
| UART | Universal Asynchronous Receiver–Transmitter | Giao tiếp nối tiếp không đồng bộ |
| VOM | Volt–Ohm–Milliammeter | Đồng hồ vạn năng |
| VSP | Voltage Speed (input) | Ngõ vào lệnh tốc độ của module SNR8503M |

### Quy ước trình bày

* Các sơ đồ do đồ án tự vẽ được lưu trong thư mục `images/`, mỗi hình có hai định dạng: `.pdf` (vector, dùng cho LaTeX) và `.png`. Mã nguồn để vẽ lại nằm trong `images/src/` (chạy `images/src/build_all.sh`). Nhãn trong sơ đồ được viết bằng tiếng Anh.
* Ảnh chụp thực tế được đánh dấu bằng mã `A-xx` (Hệ thống A) hoặc `B-xx` (Hệ thống B); nội dung và cách chụp từng ảnh được mô tả trong file `HUONG_DAN_CHUP_ANH.md`.
* Số thập phân trong văn bản dùng dấu phẩy (ví dụ 3,3 V); trong khối mã giữ nguyên dấu chấm như trong mã nguồn.
* Các chỗ còn thiếu số liệu đo hoặc thông tin cần tác giả bổ sung được đánh dấu `[TODO: …]`.

---

# CHƯƠNG 1. CƠ SỞ LÝ THUYẾT VÀ CÔNG NGHỆ

Chương này trình bày các kiến thức nền tảng được sử dụng trong đồ án: động cơ BLDC và các phương pháp chuyển mạch (có và không có cảm biến Hall), nguyên lý PWM, MOSFET và mạch driver nửa cầu, tín hiệu FG và tín hiệu tay ga, vi điều khiển STM32F407 và module SNR8503M.

## 1.1. Động cơ BLDC có cảm biến Hall và phương pháp điều khiển sáu bước

### 1.1.1. Cấu tạo và nguyên lý hoạt động

Động cơ BLDC gồm stator mang dây quấn ba pha (thường đấu sao) và rotor mang nam châm vĩnh cửu. Khác với động cơ một chiều có chổi than, việc đảo chiều dòng điện trong các cuộn dây (chuyển mạch – commutation) được thực hiện bằng **mạch điện tử** dựa trên vị trí rotor [8][9]. Trên xe đạp điện, động cơ thường là loại **động cơ moay-ơ (hub motor)** rotor ngoài, gắn trực tiếp vào bánh xe, có nhiều cặp cực; động cơ dùng trong đồ án có $p = 26$ cặp cực (xác định bằng cách đếm xung FG khi quay bánh xe bằng tay, xem mục 3.2.5).

Quan hệ giữa góc điện $\theta_e$ và góc cơ $\theta_m$, giữa tần số điện $f_e$ và tốc độ quay $n$ (vòng/phút):

$$
\theta_e = p\,\theta_m, \qquad f_e = \frac{p\,n}{60}
$$

Như vậy với $p = 26$, mỗi vòng quay của bánh xe tương ứng 26 chu kỳ điện; ở tốc độ 25 km/h (bánh xe chu vi 1,2 m quay khoảng 347 vòng/phút), tần số điện khoảng 150 Hz.

### 1.1.2. Mô hình toán và sức phản điện động

Với giả thiết ba pha đối xứng, điện áp mỗi pha (ví dụ pha $a$) đo so với điểm trung tính $n$ [9]:

$$
v_{an} = R\, i_a + L \frac{d i_a}{dt} + e_a
$$

trong đó $R$, $L$ là điện trở và điện cảm pha, $e_a$ là **sức phản điện động (BEMF)**. Với động cơ BLDC, BEMF có dạng gần hình thang theo góc điện:

$$
e_a = k_e\, \omega_m\, f_a(\theta_e), \qquad f_a(\theta_e) \in [-1, 1]
$$

với $k_e$ là hằng số BEMF (V·s/rad) và $\omega_m$ là tốc độ cơ. Mômen điện từ:

$$
T_e = \frac{e_a i_a + e_b i_b + e_c i_c}{\omega_m}
$$

Trong điều khiển sáu bước, tại mỗi thời điểm có hai pha dẫn dòng $I$ (nối tiếp) và một pha hở, khi đó $T_e \approx 2 k_e I$. Bỏ qua thành phần $L\,di/dt$ trong giá trị trung bình, điện áp dây đặt lên hai pha dẫn là $D\,V_{DC}$ (với $D$ là hệ số chu kỳ PWM, mục 1.2), suy ra:

$$
\omega_m \approx \frac{D\,V_{DC} - 2 R I}{2 k_e}
$$

Biểu thức trên cho thấy hai điều quan trọng đối với đồ án: (1) khi tải nhỏ (bánh xe quay tự do), tốc độ gần như **tỉ lệ bậc nhất với hệ số chu kỳ** $D$ và điện áp nguồn $V_{DC}$; (2) cần một dòng tối thiểu để thắng ma sát và mômen răng (cogging), nên đường đặc tính tốc độ – hệ số chu kỳ thường có một **đoạn chết** ở vùng $D$ nhỏ. Hai nhận xét này giải thích dạng của bảng hiệu chuẩn tốc độ đo được ở mục 4.3.

### 1.1.3. Cảm biến Hall

Cảm biến Hall hoạt động dựa trên hiệu ứng Hall: khi một tấm bán dẫn có dòng điện $I$ chạy qua được đặt trong từ trường có mật độ từ thông $B$ vuông góc với tấm, giữa hai cạnh bên của tấm xuất hiện điện áp Hall [8]:

$$
V_H = \frac{I\,B}{n\,q\,t}
$$

trong đó $n$ là mật độ hạt tải, $q$ là điện tích hạt tải và $t$ là bề dày tấm. Điện áp này chỉ cỡ milivôn, nên cảm biến dùng trong động cơ BLDC là một vi mạch gồm phần tử Hall, bộ khuếch đại và mạch so sánh có trễ (Schmitt trigger), cho ngõ ra số hai mức.

Trong động cơ moay-ơ, ba cảm biến Hall được gắn trên stator, đối diện dãy nam châm của rotor qua khe hở không khí, và đặt lệch nhau 120° điện. Một số động cơ dùng cách đặt 60° điện; module SNR8503M hỗ trợ cả hai cách, mặc định 120° [1]. Khoảng cách cơ khí giữa hai cảm biến là $120^\circ/p$, tức khoảng 4,6° với $p = 26$ (cũng có thể đặt cách nhau $(120^\circ + k \cdot 360^\circ)/p$ mà vẫn cho cùng tín hiệu). Cảm biến thường dùng là loại chốt (latch): ngõ ra đổi trạng thái khi cực từ đi qua cảm biến đổi từ N sang S và ngược lại. Vì vậy mỗi ngõ ra là một xung vuông có hệ số chu kỳ khoảng 50 % và tần số bằng tần số điện $f_e$, ba ngõ ra lệch nhau 120° điện (Hình 1.1a). Tùy tài liệu, ba tín hiệu được ký hiệu H1, H2, H3 (module SNR8503M) hoặc HA, HB, HC (testboard Hệ thống B); báo cáo dùng ký hiệu $H_A H_B H_C$ khi nói về mã Hall.

Ba tín hiệu Hall có các tính chất sau, được sử dụng trong đồ án:

* **Sáu mã hợp lệ:** mã 3 bit $H_A H_B H_C$ đổi giá trị sau mỗi 60° điện và lặp lại sau mỗi chu kỳ điện. Với cách đặt 120°, hai mã 000 và 111 không xuất hiện khi cảm biến hoạt động bình thường. Nếu đọc được một trong hai mã này trong thời gian dài thì nhiều khả năng cảm biến bị mất nguồn, đứt dây hoặc chập dây tín hiệu; với ngõ ra cực thu hở có điện trở kéo lên, dây tín hiệu bị đứt được đọc là mức 1.
* **Biết vị trí rotor ngay khi đứng yên:** mã Hall cho biết rotor đang nằm trong khoảng 60° điện nào kể cả khi động cơ chưa quay, nên bộ điều khiển chọn được ngay cặp pha để tạo mômen khởi động.
* **Đo tốc độ:** mỗi chu kỳ điện có 6 lần đổi mã, tức $6p = 156$ lần trong một vòng bánh xe với $p = 26$. Gọi $T_{60}$ là khoảng thời gian giữa hai lần đổi mã liên tiếp, tốc độ quay là

  $$
  n = \frac{60}{6\,p\,T_{60}}\ \text{[vòng/phút]}
  $$

  Ở 25 km/h ($f_e \approx 150$ Hz), mã Hall đổi khoảng 900 lần mỗi giây, tức khoảng 1,1 ms một lần.
* **Giao tiếp điện:** ngõ ra của cảm biến Hall trong động cơ xe đạp điện thường là loại cực thu hở (open collector), cần điện trở kéo lên đặt ở phía bộ điều khiển. Cảm biến được bộ điều khiển cấp nguồn 5 V qua bộ dây Hall 5 sợi (5 V, GND và ba dây tín hiệu). Do dây Hall đi chung cáp với ba dây pha mang dòng chuyển mạch lớn, ngõ vào thường có thêm bộ lọc RC để chống nhiễu. Hình 1.1b là mạch giao tiếp như vậy trên testboard của Hệ thống B: điện trở kéo lên 4,7 kΩ nối lên 3,3 V nên mức cao không vượt điện áp nguồn của vi điều khiển, bộ lọc 1 kΩ / 4,7 nF có hằng số thời gian 4,7 µs (mục 2.4.2).

[INSERT IMAGE: images/ch1_hall_sensor.pdf — Hình 1.1. Cảm biến Hall trong động cơ BLDC: (a) ba cảm biến đặt lệch nhau 120° điện phía trên dãy nam châm của rotor (hình khai triển) và mã Hall tại một vị trí của rotor; (b) mạch giao tiếp của một cảm biến Hall ngõ ra cực thu hở trên testboard Hệ thống B]

### 1.1.4. Điều khiển sáu bước theo cảm biến Hall

Trong điều khiển sáu bước (six-step), mỗi mã Hall ứng với một khoảng 60° điện và chọn một cặp pha dẫn: một pha nối với cực dương của nguồn, một pha nối với cực âm, pha còn lại để hở. Mỗi khi mã Hall thay đổi, bộ điều khiển chuyển sang cặp pha kế tiếp; nhờ vậy từ trường stator luôn đi trước từ trường rotor trong khoảng 60–120° điện và tạo mômen theo chiều quay [8][9]. Bảng 1.1 là một ví dụ về bảng chuyển mạch; bảng thực tế phụ thuộc vào vị trí lắp cảm biến, thứ tự nối dây Hall – pha và chiều quay của từng động cơ.

**Bảng 1.1.** Ví dụ bảng chuyển mạch sáu bước (chiều quay thuận, Hall 120°)

| Bước | Góc điện | Mã $H_A H_B H_C$ | Pha nối nguồn dương (+) | Pha nối nguồn âm (−) | Pha hở |
|---|---|---|---|---|---|
| 1 | 0–60° | 101 | U | V | W |
| 2 | 60–120° | 100 | U | W | V |
| 3 | 120–180° | 110 | V | W | U |
| 4 | 180–240° | 010 | V | U | W |
| 5 | 240–300° | 011 | W | U | V |
| 6 | 300–360° | 001 | W | V | U |

Khi cảm biến được lắp đúng vị trí, mỗi lần đổi mã Hall trùng với một thời điểm chuyển mạch tối ưu: cạnh của tín hiệu Hall đến sau điểm qua không của BEMF ở pha đang hở 30° điện (Hình 1.2). Do đó bộ điều khiển chỉ cần tra bảng mỗi khi có cạnh Hall, không phải tính thời điểm chuyển mạch. Để đảo chiều quay, bộ điều khiển đổi vai trò của hai pha dẫn (pha nối cực dương và pha nối cực âm) ứng với mỗi mã Hall; module SNR8503M chọn chiều quay bằng chân CW/CCW [1].

Tốc độ được điều chỉnh bằng cách điều chế PWM một trong hai khóa của cặp pha dẫn. Module SNR8503M dùng phương thức "PWM nhánh trên, nhánh dưới dẫn hoàn toàn" (upper arm PWM, lower arm fully open) [1].

[INSERT IMAGE: images/ch1_bldc_sixstep.pdf — Hình 1.2. Chuyển mạch sáu bước theo cảm biến Hall: mã Hall, dòng pha lý tưởng và BEMF hình thang]

### 1.1.5. Phương án dùng trong nguyên mẫu

Động cơ dùng trong đồ án có bộ dây Hall 5 sợi, và cả hai hệ thống đều điều khiển động cơ bằng **chuyển mạch sáu bước theo cảm biến Hall**:

* **Hệ thống A:** bộ dây Hall nối trực tiếp vào cổng Hall của module SNR8503M. Đây là phiên bản module dành cho động cơ có cảm biến Hall (tài liệu [1] ghi rõ động cơ không có Hall không dùng được với module này); việc đọc Hall và chuyển mạch do firmware của module đảm nhận. STM32F407 nhận tốc độ qua tín hiệu FG (mục 1.4.1). Firmware của đồ án có thêm tùy chọn đọc song song ba tín hiệu Hall để giám sát (mục 3.2.5), hiện đang tắt.
* **Hệ thống B:** ba tín hiệu Hall đi qua mạch giao tiếp ở Hình 1.1b vào STM32F103; firmware của vi điều khiển tự tra bảng chuyển mạch và điều khiển ba driver nửa cầu (mục 2.4.2 và 3.5.2).

Đối với xe đạp điện, ưu điểm chính của cảm biến Hall là vị trí rotor được biết ngay từ khi đứng yên, nên động cơ khởi động được với mômen lớn khi xe đang chở người và hoạt động ổn định ở tốc độ thấp. Đây cũng là điểm khác với các phương pháp ước lượng vị trí từ BEMF, vốn không xác định được vị trí khi rotor đứng yên. Đổi lại, động cơ cần thêm năm dây, và cảm biến có thể hỏng hoặc bị nhiễu, nên bộ điều khiển cần phát hiện được mã Hall không hợp lệ.

## 1.2. Nguyên lý điều chế độ rộng xung (PWM)

PWM là phương pháp điều khiển giá trị trung bình của điện áp bằng cách đóng – ngắt một khóa điện tử với tần số cố định và thay đổi thời gian dẫn. Với chu kỳ $T = 1/f_{PWM}$ và thời gian mức cao $t_{on}$, hệ số chu kỳ (duty cycle) và điện áp trung bình là:

$$
D = \frac{t_{on}}{T}, \qquad V_{avg} = \frac{1}{T}\int_0^T v(t)\,dt = D \cdot V_{DC}
$$

[INSERT IMAGE: images/ch1_pwm_principle.pdf — Hình 1.3. Tín hiệu PWM với hệ số chu kỳ 25 % và 75 % và điện áp trung bình tương ứng]

Trong đồ án, PWM xuất hiện với hai vai trò khác nhau:

1. **PWM công suất** bên trong bộ nghịch lưu: các MOSFET được đóng – ngắt để điều chỉnh điện áp trung bình đặt lên cuộn dây. Tần số thường được chọn trong vùng 10–20 kHz hoặc cao hơn để giảm tiếng ồn nghe thấy và gợn dòng (module SNR8503M dùng tần số sóng mang 16 kHz [1]); tần số càng cao thì gợn dòng càng nhỏ nhưng tổn hao chuyển mạch càng lớn [10].
2. **PWM làm tín hiệu lệnh**: ở Hệ thống A, STM32 không đóng – ngắt công suất mà chỉ gửi một tín hiệu PWM mức logic tới chân VSP/PWM của module SNR8503M (chấp nhận tần số 1–20 kHz, hệ số chu kỳ 10–100 %). Module hiểu hệ số chu kỳ này là lệnh tốc độ.

Trên STM32, tín hiệu PWM được tạo bằng bộ định thời (timer). Với xung nhịp timer $f_{TIM}$, bộ chia trước $PSC$, thanh ghi chu kỳ $ARR$ và thanh ghi so sánh $CCR$:

$$
f_{PWM} = \frac{f_{TIM}}{(PSC+1)(ARR+1)}, \qquad D = \frac{CCR}{ARR+1}
$$

Firmware của Hệ thống A dùng TIM3 kênh 1 (chân PC6): $f_{TIM} = 84$ MHz (APB1 42 MHz, nhân 2 cho timer), $PSC = 0$, $ARR = 16\,799$, cho $f_{PWM} = 5$ kHz và độ phân giải 16 800 mức; firmware làm việc với đơn vị 0,1 % (permille) nên mỗi bước 0,1 % tương ứng 16,8 đơn vị của $CCR$.

## 1.3. MOSFET và mạch driver cầu H / nửa cầu

### 1.3.1. MOSFET công suất

MOSFET kênh N công suất là khóa điện tử điều khiển bằng điện áp cổng – nguồn $V_{GS}$. Các thông số quan trọng khi chọn MOSFET cho bộ điều khiển động cơ là điện áp chịu đựng $V_{DS}$, dòng định mức $I_D$, điện trở dẫn $R_{DS(on)}$, điện áp ngưỡng $V_{GS(th)}$, điện tích cổng $Q_g$ và diode thân (body diode). Tổn hao gồm hai thành phần chính [10]:

$$
P_{cond} = I_{rms}^2\, R_{DS(on)}, \qquad P_{sw} \approx \frac{1}{2} V_{DS}\, I_D\, (t_r + t_f)\, f_{sw}
$$

Để MOSFET dẫn bão hòa với $R_{DS(on)}$ nhỏ, $V_{GS}$ thường cần 10–15 V, lớn hơn mức logic 3,3 V của vi điều khiển, do đó cần mạch driver cổng. Hệ thống B dùng MOSFET IRFB4115 (150 V) [6].

### 1.3.2. Cầu H, nửa cầu và bộ nghịch lưu ba pha

Một **nửa cầu (half-bridge)** gồm hai MOSFET mắc nối tiếp giữa nguồn và đất, điểm giữa nối với một pha của tải. Hai nửa cầu tạo thành **cầu H** (dùng cho động cơ DC có chổi than); ba nửa cầu tạo thành **bộ nghịch lưu ba pha** cho động cơ BLDC. Hai khóa trong cùng một nửa cầu không bao giờ được dẫn đồng thời, nếu không sẽ gây ngắn mạch nguồn (shoot-through). Vì MOSFET cần một khoảng thời gian để tắt hẳn, giữa lệnh tắt khóa này và lệnh mở khóa kia cần một **thời gian chết (dead time)**.

[INSERT IMAGE: images/ch1_three_phase_inverter.pdf — Hình 1.4. Bộ nghịch lưu ba pha sáu MOSFET cấp cho động cơ BLDC đấu sao (mô hình mỗi pha gồm R, L và BEMF)]

### 1.3.3. Driver nửa cầu và mạch bootstrap

MOSFET nhánh dưới có cực nguồn nối đất nên có thể điều khiển trực tiếp bằng điện áp 10–15 V so với đất. MOSFET nhánh trên có cực nguồn nối vào điểm giữa (pha) – điểm này dao động giữa 0 và $V_{DC}$ – nên điện áp cổng phải được tạo **so với điểm pha**. Driver nửa cầu như IR2104 giải quyết việc này bằng tầng dịch mức cao áp và **mạch bootstrap**:

* Khi khóa dưới dẫn, điểm pha $V_S$ gần bằng 0, tụ bootstrap $C_{BS}$ được nạp từ nguồn $V_{CC}$ qua diode $D_{BS}$ tới khoảng $V_{CC} - V_F$ [5].
* Khi khóa trên dẫn, $V_S$ tăng lên gần $V_{DC}$, diode $D_{BS}$ phân cực ngược, tụ $C_{BS}$ đóng vai trò nguồn nổi cấp cho tầng ra phía cao (chân $V_B$–$V_S$).
* Hệ quả: khóa dưới phải được mở định kỳ để nạp lại $C_{BS}$, nên hệ số chu kỳ của khóa trên không thể giữ 100 % liên tục trong thời gian dài.

Điện dung bootstrap được chọn sao cho độ sụt áp $\Delta V_{BS}$ trong một lần dẫn của khóa trên đủ nhỏ:

$$
C_{BS} \geq \frac{Q_{tot}}{\Delta V_{BS}}, \qquad Q_{tot} \approx Q_g + I_{qbs}\, t_{on,max} + Q_{ls}
$$

IR2104 có một ngõ vào IN (IN = 1: HO dẫn, IN = 0: LO dẫn) và một ngõ vào cho phép $\overline{SD}$ tích cực mức thấp ($\overline{SD}$ = 0: cả hai đầu ra tắt), có thời gian chết nội khoảng 520 ns [5]. Như vậy chỉ cần hai tín hiệu cho mỗi pha: IN điều chế PWM, $\overline{SD}$ chọn pha hở. Hình 1.5 là sơ đồ một nhánh (pha U) của testboard Hệ thống B, minh họa đầy đủ các thành phần: điện trở hạn dòng nạp R12, diode bootstrap D4 (UF4007, phục hồi nhanh), tụ bootstrap C25 + C26, điện trở cổng 10 Ω kèm diode xả nhanh SS14, và điện trở 10 kΩ giữ cổng ở mức thấp khi chưa có tín hiệu.

[INSERT IMAGE: images/ch1_half_bridge_bootstrap.pdf — Hình 1.5. Driver nửa cầu IR2104 với mạch bootstrap, vẽ lại từ nhánh pha U của testboard Hệ thống B (Schematic_testboard.pdf)]

Với điện tích cổng của IRFB4115 cỡ $Q_g \approx 77$ nC (giá trị điển hình [6]) và $C_{BS} = 2{,}2\,\mu F + 10\,\mu F = 12{,}2\,\mu F$, độ sụt áp trên tụ bootstrap sau mỗi lần nạp cổng chỉ khoảng:

$$
\Delta V_{BS} \approx \frac{Q_g}{C_{BS}} = \frac{77\ \text{nC}}{12{,}2\ \mu\text{F}} \approx 6{,}3\ \text{mV}
$$

nên điện dung đã chọn dư nhiều so với yêu cầu; đổi lại, lần nạp đầu tiên cần khóa dưới dẫn trong vài hằng số thời gian $\tau = R_{12}\,C_{BS} = 4{,}7\ \Omega \times 12{,}2\ \mu F \approx 57\ \mu s$.

Ngoài điện tích cổng, tụ bootstrap còn bị xả liên tục khi khóa trên dẫn. Thành phần lớn nhất trên testboard Hệ thống B là điện trở 10 kΩ giữa cổng và nguồn: nó lấy khoảng $12\ \text{V}/10\ \text{k}\Omega \approx 1{,}2$ mA, lớn hơn nhiều so với dòng tĩnh của tầng phía cao trong IR2104. Tốc độ sụt áp tương ứng là

$$
\frac{dV_{BS}}{dt} \approx \frac{1{,}2\ \text{mA}}{12{,}2\ \mu\text{F}} \approx 0{,}1\ \text{V/ms}
$$

Ở tần số PWM cỡ 10–20 kHz (chu kỳ 50–100 µs), sụt áp mỗi chu kỳ chỉ khoảng 5–10 mV. Tuy nhiên, nếu khóa trên được giữ dẫn liên tục (hệ số chu kỳ 100 % hoặc phép thử tĩnh với IN = 1), điện áp cổng giảm khoảng 2–3 V sau 20–30 ms. Vì vậy firmware của Hệ thống B nên giới hạn hệ số chu kỳ tối đa dưới 100 % (ví dụ 95–98 %), và khi đo HO–VS ở trạng thái tĩnh sẽ thấy điện áp giảm dần chứ không giữ cố định.

## 1.4. Tín hiệu FG và tín hiệu tay ga

### 1.4.1. Tín hiệu phản hồi tốc độ FG

FG (Frequency Generator) là ngõ ra số của module điều khiển động cơ, tạo một xung cho mỗi chu kỳ điện; tần số FG tỉ lệ với tốc độ quay. Với module SNR8503M [1]:

$$
n\ [\text{vòng/phút}] = \frac{60\, f_{FG}}{p}
$$

Với động cơ moay-ơ truyền động trực tiếp (tỉ số truyền 1:1), tốc độ dài của bánh xe có chu vi $C$ (m) là:

$$
v\ [\text{km/h}] = 3{,}6 \cdot C \cdot \frac{f_{FG}}{p}
$$

Ví dụ với $C = 1{,}2$ m và $p = 26$: 25 km/h tương ứng $f_{FG} \approx 150$ Hz (chu kỳ 6,6 ms), còn 5 km/h tương ứng $f_{FG} \approx 30$ Hz (chu kỳ 33 ms).

Ngoài chức năng đo tốc độ, chân FG của SNR8503M còn **mã hóa lỗi**: khi có lỗi, module phát $N$ xung mức thấp dài 200 ms (xen kẽ mức cao 200 ms), sau đó giữ mức cao 2 s rồi lặp lại; $N$ là mã lỗi (Bảng 1.5). Ở trạng thái chờ, FG ở mức thấp. Vì FG là tín hiệu 5 V, để đưa vào chân 3,3 V của STM32 cần mạch chia áp (mục 2.4.1).

[INSERT IMAGE: images/ch1_fg_signal.pdf — Hình 1.6. Tín hiệu FG: (a) xung tốc độ; (b) mã lỗi N = 4 (kẹt rotor) theo quy ước của SNR8503M]

### 1.4.2. Tín hiệu tay ga và phanh

Tay ga xe đạp điện phổ biến là **tay ga Hall** ba dây (đỏ +5 V, đen GND, xanh tín hiệu); điện áp tín hiệu thay đổi tuyến tính khoảng 0,8 V (nhả ga) đến 4,2 V (hết ga). Ưu điểm của tín hiệu tương tự này là đơn giản, nhưng phải phát hiện được các lỗi dây: đứt dây tín hiệu (điện áp về gần 0 V) hoặc chập lên 5 V (điện áp gần 5 V). Một bộ điều khiển an toàn coi cả hai trường hợp này là **lỗi** và cắt công suất, chứ không coi là "hết ga". Ngoài tay ga Hall, đồ án còn dùng **biến trở** trên board phát triển làm nguồn lệnh mặc định trên bàn thử.

Tay phanh xe đạp điện có công tắc (hoặc cảm biến Hall) đóng xuống GND khi bóp phanh, tức là tín hiệu **tích cực mức thấp**. Khi phanh được bóp, bộ điều khiển phải cắt lệnh công suất ngay lập tức, độc lập với tay ga.

## 1.5. Vi điều khiển STM32F407ZGT6 và board phát triển

STM32F407ZGT6 là vi điều khiển 32 bit lõi ARM Cortex-M4 có bộ xử lý số thực (FPU), tần số tối đa 168 MHz, 1 MB Flash, 192 KB SRAM (128 KB SRAM chính và 64 KB CCM), vỏ LQFP144 [2][3]. Bảng 1.2 liệt kê các ngoại vi được firmware của Hệ thống A sử dụng.

**Bảng 1.2.** Ngoại vi STM32F407 và tài nguyên board phát triển được sử dụng

| Ngoại vi / tài nguyên | Chân | Chức năng trong đồ án |
|---|---|---|
| TIM3 CH1 | PC6 (P11-6) | PWM lệnh tốc độ 5 kHz tới SNR8503M |
| EXTI7 + TIM5 (32 bit, 1 µs) | PC7 (P11-8) | Đo chu kỳ FG, giải mã lỗi |
| EXTI2 | PD2 (P10-2) | Ngõ vào phanh, tích cực mức thấp |
| ADC1 + DMA2 (quét nhiều kênh) | PC1, PC3 (P11-5) | Biến trở VR1, tay ga ngoài, VREFINT |
| USART1 + DMA | PA9/PA10 | Console RS232 (MAX232, DB9), 115200 8N1 |
| USART2 + DMA | PA2/PA3 | Liên kết với module Wi-Fi ESP-12E (ESP8266) |
| I2C1 | PB6/PB7 | EEPROM AT24C512 lưu cấu hình |
| FSMC | bus dữ liệu/địa chỉ | SRAM ngoài 512 KB, dùng làm heap của FreeRTOS |
| FSMC + GPIO | PG7, PG8, PC8, PC9, PC12 | LCD TFT 240×320 (ILI9341) và cảm ứng điện trở (XPT2046) |
| IWDG | — | Watchdog độc lập, timeout khoảng 1 s |
| GPIO | PE4, PF9, PF10 | LED trạng thái, tín hiệu "ESP ready", cấp nguồn ESP |

Board phát triển STM32F407ZGT6 [2] tích hợp sẵn LCD có cảm ứng, module ESP-12E, mạch RS232, EEPROM, biến trở VR1 có đệm LM358 và hai header mở rộng P10, P11 (mỗi header 10 chân, có sẵn +5 V và GND). Việc tận dụng các tài nguyên này giúp Hệ thống A tập trung vào phần điều khiển mà không phải thiết kế thêm phần cứng giao diện người dùng.

## 1.6. Module điều khiển động cơ SNR8503M

### 1.6.1. Tổng quan

Module SNR8503M_6-80V_20A HALL BLDC MODULE của hãng Snaner [1] là mạch điều khiển hoàn chỉnh cho động cơ BLDC có cảm biến Hall, dùng chip SNR8503M (vi điều khiển 32 bit tích hợp các khối chuyên dụng cho điều khiển động cơ). Module đã có sẵn tầng công suất MOSFET, mạch driver, đo dòng và firmware chuyển mạch theo Hall. Các thông số chính được tóm tắt trong Bảng 1.3.

**Bảng 1.3.** Thông số chính của module SNR8503M (theo [1])

| Thông số | Giá trị |
|---|---|
| Điện áp làm việc | 6–80 V, có bảo vệ đấu ngược nguồn |
| Dòng liên tục / dòng cực đại | 20 A (khi có tản nhiệt) / 50 A |
| Tản nhiệt | Dòng dưới 5 A: chỉ cần thông gió; trên 5 A: bắt buộc tản nhiệt cưỡng bức |
| Tần số sóng mang | 16 kHz |
| Phương thức điều chế | PWM nhánh trên, nhánh dưới dẫn hoàn toàn |
| Cảm biến Hall | 120° hoặc 60° (mặc định 120°) |
| Lệnh tốc độ (VSP/PWM) | Điện áp 0,5–5 V hoặc PWM 1–20 kHz, hệ số chu kỳ 10–100 % |
| Phản hồi tốc độ | FG: $n = 60 f_{FG}/p$ |
| Chế độ điều khiển tốc độ | Mặc định **vòng hở**; vòng kín tốc độ/dòng cần cấu hình lại firmware module |
| Bảo vệ | Tự kiểm tra MOSFET khi cấp nguồn, quá nhiệt MOSFET (> 95 °C, phục hồi < 60 °C), kẹt rotor, quá dòng (tối đa 50 A), quá áp, thấp áp |
| Giao tiếp khác | CW/CCW (hở: quay thuận, nối GND: quay ngược), UART (cần cấu hình), cổng nạp |
| Kích thước | 78 × 57 mm |

Điểm quan trọng đối với thiết kế của Hệ thống A là ở cấu hình mặc định, module chạy **vòng hở**: hệ số chu kỳ ở chân VSP/PWM quy định điện áp đặt lên động cơ chứ không quy định tốc độ. Do đó tốc độ thực tế phụ thuộc điện áp nguồn và tải, và để giới hạn tốc độ theo km/h thì lớp điều khiển phía STM32 phải **hiệu chuẩn** quan hệ giữa hệ số chu kỳ và tốc độ (mục 3.2.4).

### 1.6.2. Sơ đồ chân và mã lỗi

**Bảng 1.4.** Các chân của module SNR8503M được sử dụng (theo [1])

| Chân | Tên | Loại | Mô tả | Sử dụng trong Hệ thống A |
|---|---|---|---|---|
| 1 | GND | Nguồn | Đất nguồn công suất | Cực âm bench supply |
| 2, 3, 4 | U, V, W | Ra | Ba pha động cơ | Ba dây pha động cơ moay-ơ |
| 5 | VCC | Nguồn | Nguồn 6–80 V | Cực dương bench supply (48 V) |
| 6 | GND | Nguồn | Đất | GND tín hiệu, nối P11-10 |
| 7 | 5V | Nguồn | Ngõ ra 5 V (không khuyến nghị dùng cấp nguồn) | Để trống |
| 8 | VSP/PWM | Vào (5 V, mặc định mức thấp) | Lệnh tốc độ | PWM từ testboard P11 |
| 9 | FG | Ra (5 V, mặc định mức thấp) | Phản hồi tốc độ / mã lỗi | Về PC7 qua bộ chia áp |
| 11 | CW/CCW | Vào (mặc định mức cao) | Chiều quay | [TODO: để hở hay nối GND tùy chiều quay thực tế] |
| 12–16 | GND, H3, H2, H1, 5V | Hall | Cổng cảm biến Hall | Bộ dây Hall 5 sợi của động cơ |

**Bảng 1.5.** Mã lỗi trên chân FG (N xung thấp 200 ms, sau đó mức cao 2 s) và trên LED của module [1]

| N | Lỗi | N | Lỗi |
|---|---|---|---|
| 1 | Ngắn mạch | 6 | Quá nhiệt MOSFET |
| 2 | Thấp áp | 7, 8, 9, 11 | Dự phòng |
| 3 | Quá áp | 10 | Quá dòng |
| 4 | Kẹt rotor | 12 | Lỗi tự kiểm tra MOSFET |
| 5 | Lỗi độ lệch hệ thống (system bias) | | |

## 1.7. Các công nghệ phần mềm sử dụng

* **FreeRTOS V10.3.1** [11] qua lớp giao diện CMSIS-RTOS2: lập lịch ưu tiên có chiếm quyền, cho phép tách các chức năng có yêu cầu thời gian khác nhau (vòng điều khiển 10 ms, giao diện 100 ms, lưu EEPROM trì hoãn) thành các tác vụ độc lập.
* **LVGL 9.6** [12]: thư viện đồ họa nhúng dùng để xây dựng giao diện LCD cảm ứng.
* **STM32CubeMX / STM32 HAL**: sinh mã cấu hình ngoại vi (file `ebike-SNR8503M.ioc`).
* **CMake + Ninja, arm-none-eabi-gcc 14.2.1**: hệ thống build firmware STM32 (preset Debug/Release).
* **PlatformIO, Arduino core cho ESP8266 (espressif8266@4.2.1), ESPAsyncWebServer, LittleFS**: firmware của module Wi-Fi ESP-12E (ESP8266 [13]), phục vụ trang web điều khiển; dữ liệu thời gian thực được đẩy tới trình duyệt bằng **Server-Sent Events (SSE)**.
* **CRC-16/CCITT-FALSE**: mã kiểm tra cho các khung dữ liệu giữa STM32 và ESP8266 và cho bản ghi cấu hình trong EEPROM (đa thức $x^{16} + x^{12} + x^5 + 1$, giá trị khởi tạo 0xFFFF).
* **Kiểm thử trên máy tính (host test)**: các module không phụ thuộc phần cứng (tính tốc độ từ FG, giải mã lỗi, hiệu chuẩn tốc độ, giao thức) được biên dịch bằng gcc trên PC và kiểm tra tự động.

# CHƯƠNG 2. PHÂN TÍCH VÀ THIẾT KẾ HỆ THỐNG

## 2.1. Lý do thiết kế hai hệ thống

Một bộ điều khiển xe đạp điện hoàn chỉnh gồm hai lớp chức năng gắn chặt với nhau: **lớp công suất** (nghịch lưu ba pha, driver cổng, chuyển mạch theo vị trí rotor, bảo vệ quá dòng) và **lớp điều khiển** (đọc tay ga và phanh, logic an toàn, giới hạn tốc độ, hiển thị, cấu hình). Nếu xây dựng cả hai lớp cùng lúc thì khi động cơ không quay sẽ rất khó xác định lỗi nằm ở đâu, đồng thời rủi ro hư hỏng phần cứng (ngắn mạch nhánh cầu, quá dòng) là đáng kể. Vì vậy đồ án chia việc khảo sát thành hai hệ thống, đi **từ cơ bản đến phức tạp**:

* **Hệ thống A – chỉ gửi lệnh PWM.** Lớp công suất được giao cho module thương mại SNR8503M đã có sẵn firmware chuyển mạch theo Hall và các chức năng bảo vệ. STM32F407 chỉ cần tạo một tín hiệu PWM mức logic làm lệnh tốc độ và đọc lại tín hiệu FG. Cách làm này cho phép nhanh chóng có một động cơ quay ổn định để tập trung xây dựng và kiểm chứng lớp điều khiển, đồng thời tìm hiểu hành vi thực tế của một bộ điều khiển thương mại (chế độ vòng hở, đặc tính tốc độ theo hệ số chu kỳ, mã lỗi FG).
* **Hệ thống B – trực tiếp điều khiển driver và MOSFET.** Testboard tự thiết kế thay thế module SNR8503M bằng mạch công suất riêng: vi điều khiển tự đọc cảm biến Hall, tự quyết định cặp pha dẫn và tạo tín hiệu cho ba driver nửa cầu IR2104 điều khiển sáu MOSFET. Đây là mức khảo sát sâu hơn, bao gồm cả mạch driver cổng, bootstrap, thời gian chết và đo dòng.

Hai hệ thống dùng chung động cơ, bộ dây Hall, nguồn thử nghiệm và quy trình an toàn. Hệ thống A đóng vai trò **hệ quy chiếu** khi gỡ lỗi Hệ thống B (ví dụ: so sánh mã Hall, chiều quay, tốc độ ở cùng hệ số chu kỳ), và lớp điều khiển của Hệ thống A có thể được chuyển sang Hệ thống B khi tầng công suất của B hoạt động ổn định.

[INSERT IMAGE: images/ch2_scope_systemA_vs_systemB.pdf — Hình 2.1. Phạm vi khảo sát của hai hệ thống: Hệ thống A chỉ gửi lệnh PWM tới module có sẵn; Hệ thống B tự điều khiển driver và MOSFET]

**Bảng 2.1.** So sánh hai hệ thống

| Tiêu chí | Hệ thống A | Hệ thống B |
|---|---|---|
| Vi điều khiển | STM32F407ZGT6 (board phát triển) | STM32F103C8T6 (module Blue Pill) |
| Tầng công suất | Có sẵn trong module SNR8503M | Tự thiết kế: 3 × IR2104 + 6 × IRFB4115 |
| Chuyển mạch theo Hall | Do firmware của module thực hiện | Do firmware STM32F103 thực hiện (dự kiến) |
| Tín hiệu do MCU tạo ra | 1 PWM lệnh tốc độ 5 kHz | 3 tín hiệu IN (PWM) + 3 tín hiệu $\overline{SD}$ |
| Phản hồi | FG (tốc độ, mã lỗi); tùy chọn đọc song song 3 tín hiệu Hall (đang tắt) | 3 tín hiệu Hall, dòng nhánh dưới (shunt) |
| Bảo vệ công suất | Của module (quá dòng, quá nhiệt, kẹt rotor…) | Cầu chì, đo dòng; bảo vệ bằng firmware (dự kiến) |
| Giao diện người dùng | LCD cảm ứng, web (ESP8266), RS232 | Chưa có (LED, SWD) |
| Trạng thái | **Hoạt động**, đã kiểm thử trên bàn thử | **Đang phát triển**: đã hàn, cấp điện nhưng bánh xe chưa quay |

## 2.2. Yêu cầu chức năng và phi chức năng

### 2.2.1. Hệ thống A

**Bảng 2.2.** Yêu cầu chức năng của Hệ thống A

| Mã | Yêu cầu chức năng |
|---|---|
| FR-A1 | Đọc lệnh ga từ biến trở VR1 trên board (nguồn mặc định) hoặc từ tay ga Hall ngoài; chọn nguồn ga trên LCD hoặc bằng lệnh console. |
| FR-A2 | Loại bỏ vùng chết 3 % ở đầu hành trình tay ga và chuẩn hóa lại phần còn lại về 0–100 %. |
| FR-A3 | Chỉ kích hoạt đầu ra (arming) khi tay ga đã về 0 liên tục ít nhất 200 ms: sau khởi động, sau khi phanh, sau lỗi và sau khi đổi nguồn ga. |
| FR-A4 | Khi bóp phanh: cắt PWM ngay lập tức trong ngắt; chỉ cho chạy lại khi phanh đã nhả ít nhất 50 ms và tay ga đã về 0. |
| FR-A5 | Tạo PWM 5 kHz trên PC6; qua testboard P11 thành tín hiệu 0/5 V tới chân VSP/PWM của SNR8503M; ánh xạ đầu ra 0–100 % sang hệ số chu kỳ 10–100 % (dưới 0,5 % thì xuất 0 %). |
| FR-A6 | Giới hạn tốc độ tối đa trong khoảng 10–26 km/h, bước 1 km/h, mặc định 15 km/h, dựa trên bảng hiệu chuẩn hệ số chu kỳ – tốc độ và bộ hạn chế (governor) dùng tốc độ đo từ FG. |
| FR-A7 | Đo tốc độ bánh xe (km/h) và tốc độ động cơ (vòng/phút) từ chu kỳ tín hiệu FG; giải mã mã lỗi của module trên chân FG. |
| FR-A8 | Phát hiện lỗi và cắt đầu ra: tay ga ngoài ngoài dải (< 0,4 V hoặc > 4,7 V trong 100 ms), lỗi module SNR8503M, lỗi ADC; cảnh báo khi FG bị nhiễu. |
| FR-A9 | Hiển thị trên LCD cảm ứng: trạng thái, tốc độ, giới hạn tốc độ, mức ga và đầu ra, nguồn ga, hệ số chu kỳ PWM, lỗi; màn hình đặt tốc độ tối đa. |
| FR-A10 | Lưu tốc độ tối đa vào EEPROM và khôi phục khi khởi động. |
| FR-A11 | Cung cấp trang web qua điểm truy cập Wi-Fi của ESP8266: xem trạng thái và nhật ký theo thời gian thực, đặt tốc độ tối đa, gửi lệnh console. |
| FR-A12 | Console RS232 (115200 8N1) với các lệnh `help`, `status`, `max`, `src`, `fg`, `tasks`, `reboot`; ghi nhật ký sự kiện ra RS232 và web. |

**Bảng 2.3.** Yêu cầu phi chức năng của Hệ thống A

| Mã | Yêu cầu phi chức năng |
|---|---|
| NFR-A1 | **An toàn khi có sự cố (fail-safe):** mọi trạng thái không xác định (reset, đang nạp firmware, treo chương trình, mất nguồn STM32) phải làm chân VSP/PWM của module ở mức thấp, tức động cơ dừng. |
| NFR-A2 | **Thời gian thực:** vòng điều khiển chu kỳ 10 ms; phản ứng với phanh trong chương trình ngắt, không phụ thuộc chu kỳ vòng điều khiển. |
| NFR-A3 | **Giám sát:** tác vụ Control phải báo "còn sống" trong 100 ms, các tác vụ khác trong 3 s; quá hạn thì cắt PWM, sau đó IWDG (khoảng 1 s) khởi động lại vi điều khiển. |
| NFR-A4 | **Toàn vẹn dữ liệu:** khung truyền STM32–ESP8266 và bản ghi cấu hình trong EEPROM có CRC-16; ghi luân phiên hai bản ghi A/B và đọc lại để kiểm tra. |
| NFR-A5 | **Tương thích mức điện áp:** mọi tín hiệu giữa STM32 (3,3 V) và module (5 V) phải qua mạch chuyển mức phù hợp. |
| NFR-A6 | **Dễ bảo trì và kiểm thử:** tham số tập trung trong `App/config.h` với kiểm tra tĩnh khi biên dịch; logic không phụ thuộc phần cứng được kiểm thử tự động trên máy tính. |
| NFR-A7 | **Phản hồi giao diện:** telemetry gửi lên web 10 lần/giây; LCD cập nhật mỗi 100 ms. |
| NFR-A8 | **An toàn thử nghiệm:** chỉ vận hành trên bàn thử với nguồn giới hạn dòng (48 V, tối đa 2 A) và bánh xe không chạm đất. |

### 2.2.2. Hệ thống B

Các yêu cầu dưới đây là **mục tiêu thiết kế** của testboard; ở thời điểm viết báo cáo chúng chưa được kiểm chứng đầy đủ (mục 3.5).

**Bảng 2.4.** Yêu cầu chức năng (mục tiêu) của Hệ thống B

| Mã | Yêu cầu chức năng |
|---|---|
| FR-B1 | Đọc ba tín hiệu Hall (PB6, PB7, PB8 – kênh của TIM4) và xác định bước chuyển mạch theo bảng sáu bước. |
| FR-B2 | Tạo tín hiệu cho ba driver IR2104: IN từ TIM1_CH1–CH3 (PA8, PA9, PA10), $\overline{SD}$ từ PB13, PB14, PB15. |
| FR-B3 | Đọc tay ga (PA4), phanh (PA5) và công tắc chọn tốc độ SP1/SP3 (PB10, PB11). |
| FR-B4 | Đo dòng tổng nhánh dưới qua điện trở shunt 2,5 mΩ và mạch khuếch đại vi sai MCP601 (ngõ ra I_sense về PB0). |
| FR-B5 | Tạo nguồn logic 12 V, 5 V, 3,3 V từ pin 48–60 V sau khóa điện; nạp và gỡ lỗi qua SWD (P3). |
| FR-B6 | Khi tầng công suất hoạt động: chuyển lớp điều khiển của Hệ thống A (arming, ramp, giới hạn tốc độ, xử lý lỗi) sang. |

**Bảng 2.5.** Yêu cầu phi chức năng (mục tiêu) của Hệ thống B

| Mã | Yêu cầu phi chức năng |
|---|---|
| NFR-B1 | Làm việc với pin 48–60 V: MOSFET 150 V, tụ bus 100 V, nguồn logic chịu được điện áp vào tới 80 V. |
| NFR-B2 | Bảo vệ: cầu chì 25 A cho mạch công suất, cầu chì 1 A và diode chống đấu ngược cho mạch logic, diode TVS triệt quá áp. |
| NFR-B3 | Fail-safe: khi vi điều khiển chưa chạy, chân $\overline{SD}$ bị kéo xuống (100 kΩ) làm cả hai MOSFET của mỗi nhánh tắt; cổng MOSFET có điện trở 10 kΩ xuống cực nguồn. |
| NFR-B4 | Tách đất công suất (POWER_GND) và đất tín hiệu (GND), nối tại một điểm (NT1 – star ground). |
| NFR-B5 | Đưa vào hoạt động theo từng giai đoạn, mỗi giai đoạn có giới hạn dòng (mục 3.5.3). |

## 2.3. Kiến trúc tổng quan

### 2.3.1. Kiến trúc Hệ thống A

Hình 2.2 trình bày kiến trúc phần cứng của Hệ thống A. Board STM32F407ZGT6 là trung tâm, giao tiếp với người dùng qua LCD cảm ứng, với máy tính qua RS232 và với điện thoại qua module ESP-12E (ESP8266) đóng vai trò điểm truy cập Wi-Fi. Testboard nhỏ cắm vào header P11 làm nhiệm vụ chuyển mức tín hiệu giữa STM32 (3,3 V) và module SNR8503M (5 V). Module SNR8503M nhận nguồn từ bench supply 48 V và điều khiển động cơ moay-ơ qua ba dây pha, đọc vị trí rotor qua bộ dây Hall.

[INSERT IMAGE: images/ch2_systemA_architecture.pdf — Hình 2.2. Kiến trúc phần cứng của Hệ thống A]

Phần mềm trên STM32 được tổ chức thành các tác vụ FreeRTOS và các chương trình phục vụ ngắt (Hình 2.3, Bảng 2.6). Các tác vụ trao đổi dữ liệu qua ba cấu trúc dùng chung (ảnh chụp telemetry, cấu hình, vòng đệm nhật ký), được sao chép trong các đoạn tới hạn ngắn để tránh tranh chấp.

[INSERT IMAGE: images/ch2_software_tasks.pdf — Hình 2.3. Kiến trúc phần mềm của Hệ thống A: ngắt, tác vụ FreeRTOS và ngoại vi]

**Bảng 2.6.** Các tác vụ FreeRTOS của firmware Hệ thống A

| Tác vụ | Ưu tiên (CMSIS-RTOS2) | Chu kỳ | Ngăn xếp | Chức năng |
|---|---|---|---|---|
| Supervisor | Realtime | 20 ms | 1,5 KB | Kiểm tra heartbeat các tác vụ, nạp IWDG; cắt PWM khi tác vụ Control bị treo |
| Control | High | 10 ms | 2 KB | Vòng điều khiển tay ga, máy trạng thái, giới hạn tốc độ, xuất PWM |
| EspLink | AboveNormal | ≤ 10 ms | 2 KB | Giao thức với ESP8266: gửi `$TEL` 10 Hz, `$INF`, `$LOG`; nhận `$CMD`, trả `$ACK` |
| GUI_Task | Normal | 100 ms | 8 KB | Giao diện LVGL trên LCD cảm ứng |
| CommandParser | Normal | theo sự kiện | 2 KB | Phân tích lệnh console từ RS232 và từ web |
| ledBlinking | Normal | 1 s / 250 ms | 512 B | LED trạng thái: 1 Hz bình thường, 4 Hz khi phanh hoặc lỗi |
| LogTx | BelowNormal | theo sự kiện | 1,5 KB | Đẩy vòng đệm nhật ký ra RS232 |
| Service | Low | 100 ms | 1,5 KB | Ghi EEPROM trì hoãn, các công việc nền |

Các ngắt (cùng mức ưu tiên NVIC 5, chỉ gọi API an toàn với FreeRTOS): EXTI2 (phanh, cưỡng bức PWM về mức thấp ngay trong ngắt), EXTI9_5 (cạnh tín hiệu FG, gắn nhãn thời gian 1 µs bằng TIM5), ADC1 + DMA2 (quét kênh tương tự liên tục), USART1/USART2 + DMA, DMA2 Stream1 (đẩy dữ liệu ra LCD qua FSMC).

### 2.3.2. Kiến trúc Hệ thống B

Hình 2.4 trình bày kiến trúc của Hệ thống B. Module Blue Pill (STM32F103C8T6) nhận tín hiệu Hall, tay ga, phanh và công tắc tốc độ qua khối điều hòa tín hiệu về mức 3,3 V, tạo tín hiệu IN và $\overline{SD}$ cho ba driver IR2104. Mỗi driver điều khiển một nửa cầu gồm hai MOSFET IRFB4115. Dòng điện tổng của nhánh dưới chạy qua shunt 2,5 mΩ, được khuếch đại bởi MCP601 và đưa về ADC. Khối nguồn logic tạo các mức 12 V (driver), 5 V (cảm biến Hall, tay ga) và 3,3 V (vi điều khiển) từ pin.

[INSERT IMAGE: images/ch2_systemB_architecture.pdf — Hình 2.4. Kiến trúc phần cứng của Hệ thống B (testboard tự thiết kế)]

## 2.4. Thiết kế mạch testboard

### 2.4.1. Testboard P11 của Hệ thống A

Testboard P11 là một mạch nhỏ cắm vào header P11 của board phát triển, gồm ba khối độc lập (Hình 2.5). Giá trị linh kiện trong hình lấy theo tài liệu thiết kế của dự án (`docs/PINOUT.md`). [TODO: đối chiếu với giá trị linh kiện thực tế đã hàn trên testboard]

[INSERT IMAGE: images/ch2_p11_testboard_schematic.pdf — Hình 2.5. Sơ đồ nguyên lý testboard P11: (1) tầng PWM out hai transistor 2N3904; (2) chia áp FG; (3) chia áp tay ga ngoài]

**Bảng 2.7.** Gán chân header P11 trong Hệ thống A

| Chân P11 | Chân MCU | Tín hiệu | Nối tới |
|---|---|---|---|
| P11-2 | PG12 (EXTI12) | HALL_A (tùy chọn) | Dây H1 tại cổng Hall của SNR8503M qua bộ chia 47 kΩ / 100 kΩ – chưa lắp, chức năng đang tắt |
| P11-4 | PG13 (EXTI13) | HALL_B (tùy chọn) | Dây H2, mạch như trên – chưa lắp |
| P11-5 | PC3 (ADC1_IN13) | EXT_THROTTLE | Dây tín hiệu tay ga qua bộ chia 10 kΩ / 15 kΩ |
| P11-6 | PC6 (TIM3_CH1) | THROTTLE_PWM | Tầng 2 × 2N3904 → chân 8 VSP/PWM của SNR8503M |
| P11-7 | PG14 (EXTI14) | HALL_C (tùy chọn) | Dây H3, mạch như trên – chưa lắp |
| P11-8 | PC7 (EXTI7) | MOTOR_FG | Chân 9 FG của SNR8503M qua bộ chia 47 kΩ / 100 kΩ |
| P11-9 | — | +5 V | Nguồn cho tầng transistor và dây đỏ tay ga |
| P11-10 | — | GND | Chân 6 GND của SNR8503M, dây đen tay ga |

Ba chân P11-2, P11-4 và P11-7 dành cho chức năng trích tín hiệu Hall (Hall tap): mỗi dây H1–H3 tại cổng Hall của module được nối song song, qua bộ chia 47 kΩ / 100 kΩ giống ngõ vào FG, tới một chân ngắt ngoài của STM32. Tải thêm khoảng 147 kΩ trên mỗi dây Hall rất nhỏ so với điện trở kéo lên thường dùng cho cảm biến Hall (cỡ vài kΩ), nên không ảnh hưởng tới việc đọc Hall của module. Firmware đã hỗ trợ chức năng này (mục 3.2.5) nhưng đang tắt, và testboard P11 hiện tại chưa lắp ba bộ chia tương ứng.

Ngõ vào phanh dùng header P10 (P10-2, PD2) với điện trở 1 kΩ nối tiếp, tụ 100 nF xuống GND và điện trở kéo lên bên trong vi điều khiển. [TODO: mô tả cách tạo tín hiệu phanh trên bàn thử, ví dụ công tắc nối PD2 xuống GND hoặc tay phanh thật]

#### a) Tầng PWM out dùng hai transistor NPN 2N3904

Chân VSP/PWM của SNR8503M là ngõ vào mức 5 V, trong khi PC6 của STM32 chỉ ra mức 3,3 V. Mức 3,3 V có thể không được nhận là mức cao, và nếu module lấy trung bình tín hiệu PWM thì lệnh chỉ đạt khoảng 3,3/5 giá trị mong muốn. Ngoài ra, yêu cầu NFR-A1 đòi hỏi chân 8 phải ở mức thấp khi PC6 ở trạng thái trở kháng cao (reset, nạp firmware). Các mạch chuyển mức hai chiều dùng MOSFET BSS138 có điện trở kéo lên 5 V **không** đáp ứng yêu cầu này: khi PC6 không chủ động kéo xuống, phía 5 V bị kéo lên mức cao, tương đương lệnh 100 % ga.

Mạch được chọn gồm hai tầng đảo nối tiếp, cho kết quả **không đảo** và **mặc định ở mức thấp**:

* PC6 → điện trở kéo xuống 10 kΩ → điện trở base 4,7 kΩ → base Q1.
* Collector Q1 → 10 kΩ lên +5 V, đồng thời → 10 kΩ → base Q2.
* Collector Q2 → 4,7 kΩ lên +5 V, đồng thời → 100 Ω → chân 8 của module.

**Bảng 2.8.** Bảng trạng thái tầng PWM out

| PC6 | Q1 | Q2 | Chân 8 (VSP/PWM) | Ý nghĩa |
|---|---|---|---|---|
| 0 V | Tắt | Bão hòa | ≈ 0,1 V | Không ga |
| 3,3 V | Bão hòa | Tắt | ≈ 5 V (qua 4,7 kΩ) | Mức cao của PWM |
| Trở kháng cao (reset, nạp, treo) | Tắt (10 kΩ kéo xuống) | Bão hòa | ≈ 0,1 V | **Fail-safe: động cơ dừng** |

Kiểm tra điều kiện bão hòa (lấy $V_{BE} \approx 0{,}7$ V, $V_{CE(sat)} \approx 0{,}1$ V):

$$
I_{B1} \approx \frac{3{,}3 - 0{,}7}{4{,}7\,\text{k}\Omega} \approx 0{,}55\ \text{mA}, \qquad I_{C1} \approx \frac{5}{10\,\text{k}\Omega} = 0{,}5\ \text{mA}
$$

$$
I_{B2} \approx \frac{5 - 0{,}7}{10\,\text{k}\Omega + 10\,\text{k}\Omega} \approx 0{,}22\ \text{mA}, \qquad I_{C2} \approx \frac{5}{4{,}7\,\text{k}\Omega} \approx 1{,}06\ \text{mA}
$$

Điện trở kéo xuống 10 kΩ nằm ở phía PC6 (trước điện trở base) nên không làm giảm dòng base của Q1; nó chỉ lấy thêm khoảng 0,33 mA từ chân PC6. Hệ số khuếch đại cưỡng bức $I_C/I_B$ của Q1 khoảng 1 và của Q2 khoảng 5, nhỏ hơn nhiều so với $h_{FE}$ tối thiểu của 2N3904 (cỡ vài chục ở các dòng này), nên cả hai transistor bão hòa chắc chắn. Thời gian trễ của tầng ước lượng khoảng 1 µs, tức khoảng 0,5 % chu kỳ ở 5 kHz; sai số này nhỏ so với bước điều chỉnh và đã được bù một phần bởi bảng hiệu chuẩn. Mức cao thực tế tại chân 8 phụ thuộc trở kháng vào của module (chưa biết) do có 4,7 kΩ nối tiếp. [TODO: đo điện áp mức cao tại chân 8 bằng oscilloscope, ảnh A-09]

#### b) Mạch chia áp FG (5 V → 3,3 V)

Chân FG của module ra mức 5 V. Bộ chia 47 kΩ nối tiếp và 100 kΩ xuống GND cho:

$$
V_{PC7} = 5 \cdot \frac{100}{47 + 100} \approx 3{,}40\ \text{V}
$$

Đây là mức cao hợp lệ của STM32 và không vượt giới hạn của chân chịu 5 V (FT) kể cả khi STM32 mất nguồn. Điện trở kéo bên trong của PC7 phải tắt (No pull). Dòng tải lên ngõ ra FG chỉ khoảng $5/147\,\text{k}\Omega \approx 34\ \mu\text{A}$, và hằng số thời gian với điện dung chân cỡ 10 pF chỉ khoảng 0,3 µs, không ảnh hưởng tới phép đo chu kỳ FG (tối thiểu vài ms).

#### c) Mạch chia áp tay ga ngoài

Bộ chia 10 kΩ / 15 kΩ có tỉ số $15/(10+15) = 0{,}6$, kèm tụ 100 nF:

$$
V_{PC3} = 0{,}6\, V_{thr}, \qquad f_c = \frac{1}{2\pi\,(10\,\text{k}\Omega \parallel 15\,\text{k}\Omega)\cdot 100\ \text{nF}} \approx 265\ \text{Hz}
$$

Khi hết ga (khoảng 4,2 V) điện áp tại ADC là 2,52 V; nếu dây tín hiệu chập lên 5 V thì điện áp tại ADC chỉ 3,0 V, vẫn an toàn cho ADC (tham chiếu 3,3 V). Firmware ánh xạ 1,1–3,9 V (tại dây tay ga) thành 0–100 % và coi điện áp < 0,4 V hoặc > 4,7 V kéo dài 100 ms là lỗi dây ga (mục 2.5.3). [TODO: đo điện áp thực tế của tay ga đang dùng khi nhả và khi hết ga; chỉnh `CFG_EXT_THR_MIN_MV`/`CFG_EXT_THR_MAX_MV` nếu cần]

### 2.4.2. Testboard của Hệ thống B

Testboard Hệ thống B được thiết kế trên phần mềm Altium (file `main.SchDoc`, ngày 12/04/2026), sơ đồ đầy đủ ở file `Schematic_testboard.pdf`. [TODO: ghi rõ testboard là PCB đặt gia công hay mạch hàn trên board đục lỗ; kích thước]

[INSERT IMAGE: Schematic_testboard.pdf (xuất từng trang thành hình) — Hình 2.6. Sơ đồ nguyên lý testboard Hệ thống B]

**Bảng 2.9.** Các khối chính của testboard Hệ thống B

| Khối | Linh kiện chính | Ghi chú thiết kế |
|---|---|---|
| Nguồn vào công suất | Đầu nối P1 (48–60 V), cầu chì F2 25 A / 80 VDC (chậm) | Cấp VBAT_POWER cho ba nửa cầu |
| Tụ bus DC | C27–C29: 3 × 220 µF / 100 V; mỗi nhánh thêm 100 nF / 100 V + 1 µF | Giảm gợn áp và cảm kháng đường nguồn khi chuyển mạch |
| Nguồn logic | Khóa điện (P2), F1 1 A, diode SS210, 2 × SMBJ36A nối tiếp; XL7015 → 12 V; XL1509-5.0 → 5 V; AMS1117-3.3 → 3,3 V | TVS nối tiếp có điện áp làm việc 72 V; $V_{12} = 1{,}25\,(1 + 34/3{,}9) \approx 12{,}15$ V |
| Vi điều khiển | Blue Pill STM32F103C8T6 (72 MHz), SWD (P3), LED1 (PB1) | TIM1 có ngõ ra bù và thời gian chết phần cứng [4] |
| Driver cổng | 3 × IR2104 (U5, U6, U8); IN và $\overline{SD}$ qua 470 Ω; $\overline{SD}$ kéo xuống 100 kΩ | Bootstrap: R12 4,7 Ω + UF4007 + 2,2 µF / 50 V + 10 µF; tụ nguồn 12 V: 100 nF + 100 µF / 25 V |
| MOSFET | 6 × IRFB4115 (Q1–Q6) | Cổng: 10 Ω nối tiếp + diode SS14 xả nhanh, 10 kΩ cổng – nguồn |
| Đo dòng | Shunt 2 × 5 mΩ song song (2,5 mΩ), MCP601 [7] khuếch đại vi sai hệ số 47, lọc 1 kΩ / 220 nF | Ngõ ra I_sense về PB0 |
| Ngõ vào Hall | P6/P12; tùy loại cảm biến: hở collector (kéo lên 4,7 kΩ, lọc 1 kΩ + 4,7 nF) hoặc đẩy – kéo 5 V (chia 12 kΩ / 20 kΩ + 4,7 nF) | Về PB6, PB7, PB8 |
| Ngõ vào khác | Tay ga (PA4), phanh (PA5), SP1/SP3 (PB10/PB11) | |
| Đầu ra pha | P7, P8, P11 (U, V, W) | P11 ở đây là ký hiệu đầu nối trên sơ đồ testboard Hệ thống B, khác header P11 của board STM32F407 trong Hệ thống A |
| Đất | POWER_GND và GND nối tại NT1 | Tránh dòng công suất chạy qua đất tín hiệu |

Một số tính toán thiết kế chính:

* **Đo dòng:** điện áp ra của mạch khuếch đại vi sai (tham chiếu GND, nguồn đơn 3,3 V) là
  $$
  V_{I} = 47 \cdot R_{sh} \cdot I = 47 \cdot 2{,}5\ \text{m}\Omega \cdot I = 0{,}1175\ \text{V/A} \cdot I
  $$
  nên về lý thuyết dải đo khoảng 0–28 A ứng với 0–3,3 V (giới hạn thực tế còn phụ thuộc dải ra của MCP601); mạch chỉ đo được dòng dương (dòng động cơ), dòng âm bị cắt về 0. Bộ lọc 1 kΩ / 220 nF có tần số cắt khoảng 720 Hz, phù hợp cho bảo vệ quá dòng mức trung bình, không đủ nhanh để bắt dòng đỉnh trong từng chu kỳ PWM.
* **Bootstrap:** đã tính ở mục 1.3.3; điện dung 12,2 µF dư nhiều so với điện tích cổng của IRFB4115, nhưng điện trở 10 kΩ cổng – nguồn xả tụ khoảng 0,1 V/ms khi khóa trên dẫn, nên hệ số chu kỳ tối đa cần nhỏ hơn 100 % để tụ được nạp lại trong mỗi chu kỳ PWM.
* **Ngõ vào Hall:** bộ lọc 1 kΩ / 4,7 nF có hằng số thời gian 4,7 µs (tần số cắt khoảng 34 kHz), lớn hơn nhiều so với tần số Hall tối đa (khoảng 150 Hz điện ở 25 km/h) nhưng đủ loại nhiễu chuyển mạch ngắn.
* **Điều khiển IR2104 bằng TIM1:** chân IN được nối với kênh chính TIM1_CHx và chân $\overline{SD}$ được nối với kênh bù TIM1_CHxN. Trong điều khiển sáu bước, $\overline{SD}$ không phải là tín hiệu bù của IN mà là tín hiệu **chọn pha**: pha dẫn PWM có $\overline{SD}$ = 1 và IN = PWM; pha nối âm có $\overline{SD}$ = 1 và IN = 0; pha hở có $\overline{SD}$ = 0. Do đó firmware cần cấu hình các kênh bù ở chế độ cưỡng bức mức (forced active/inactive) và cập nhật đồng bộ khi chuyển bước (sự kiện COM của TIM1), thay vì dùng chế độ PWM bù thông thường. Thời gian chết giữa HO và LO đã được IR2104 tạo bên trong.

## 2.5. Các biểu đồ phân tích và thiết kế

### 2.5.1. Biểu đồ Use Case của Hệ thống A

Biểu đồ Use Case (Hình 2.7) xác định bốn tác nhân: **Operator** (người lái/người thử nghiệm, thao tác tay ga, phanh, LCD), **Developer** (máy tính qua RS232), **Web user** (điện thoại hoặc laptop qua Wi-Fi) và **SNR8503M** (tác nhân phụ nhận lệnh PWM và trả tín hiệu FG). Các ca sử dụng chính: điều chỉnh tốc độ bằng tay ga (UC1), chọn nguồn ga (UC2), cắt công suất bằng phanh (UC3), đặt tốc độ tối đa trên LCD (UC4) hoặc trên web (UC9), xem trạng thái trên LCD (UC5) hoặc trên web (UC6), chạy lệnh console (UC7), hiệu chuẩn bánh xe và bảng tốc độ (UC8). Các ca sử dụng bao hàm (include) gồm: chỉ kích hoạt đầu ra sau khi nhả ga, giới hạn tốc độ, lưu cấu hình vào EEPROM, gửi lệnh PWM tới module; ca mở rộng (extend): phát hiện và báo lỗi (bao gồm mã lỗi FG của SNR8503M).

[INSERT IMAGE: images/ch2_usecase_systemA.pdf — Hình 2.7. Biểu đồ Use Case của Hệ thống A]

### 2.5.2. Máy trạng thái của bộ điều khiển

Trạng thái của bộ điều khiển được suy ra lại trong mỗi chu kỳ 10 ms theo thứ tự ưu tiên **INIT > BRAKE > FAULT > ARMING > DRIVE/READY** (Hình 2.8, Bảng 2.10). Cách suy ra theo ưu tiên bảo đảm rằng phanh và lỗi luôn lấn át lệnh ga, bất kể trạng thái trước đó.

[INSERT IMAGE: images/ch2_fsm_controller.pdf — Hình 2.8. Máy trạng thái của bộ điều khiển (Hệ thống A)]

**Bảng 2.10.** Các trạng thái và điều kiện chuyển

| Trạng thái | Ý nghĩa | Đầu ra PWM | Điều kiện chuyển đi |
|---|---|---|---|
| INIT | 100 ms đầu sau reset, chờ các ngõ vào ổn định | Cưỡng bức mức thấp | Hết 100 ms → ARMING |
| ARMING | Đầu ra chưa được kích hoạt (sau khởi động, phanh, lỗi, đổi nguồn ga) | 0 | Ga ≤ 3 % liên tục 200 ms → READY |
| READY | Đã kích hoạt, ga bằng 0 | 0 | Ga > 3 % → DRIVE |
| DRIVE | Đang cấp lệnh cho module | Theo ga, giới hạn tốc độ, ramp | Đầu ra giảm về 0 → READY |
| BRAKE | Phanh đang bóp | Cưỡng bức mức thấp | Nhả phanh ≥ 50 ms và không có lỗi cắt → ARMING |
| FAULT | Có lỗi cắt (THR, MOD, ADC, LINK; UV/OV/OC nếu bật đo) | Cưỡng bức mức thấp | Hết lỗi → ARMING |

### 2.5.3. Chuỗi xử lý tín hiệu tay ga

Hình 2.9 là sơ đồ khối của chuỗi xử lý từ tay ga tới module. Các phép tính được thực hiện bằng số nguyên với đơn vị phần nghìn (‰).

[INSERT IMAGE: images/ch2_throttle_signal_chain.pdf — Hình 2.9. Chuỗi xử lý tín hiệu tay ga của Hệ thống A]

1. **Chuẩn hóa ngõ vào.** Biến trở: giá trị ADC 150–3950 ánh xạ thành 0–1000 ‰. Tay ga ngoài: 1,1–3,9 V tại dây ánh xạ thành 0–1000 ‰ (sau khi bù tỉ số chia 0,6).
2. **Vùng chết và chuẩn hóa lại** (với $d_r$ là lệnh thô, $DB = 30$ ‰):
   $$
   d = \begin{cases} 0 & d_r \le DB \\[2pt] \left\lfloor \dfrac{(d_r - DB)\cdot 1000}{1000 - DB} \right\rfloor & d_r > DB \end{cases}
   $$
3. **Giới hạn tốc độ (chế độ SCALE).** Từ tốc độ tối đa $v_{max}$, bảng hiệu chuẩn cho hệ số chu kỳ $D_{cap}$ (nội suy tuyến tính, mục 3.2.4); quy đổi về thang đầu ra: $cap = \operatorname{round}\big((D_{cap} - 100)\cdot 1000/900\big)$. Mục tiêu: $target = d \cdot cap / 1000$. Như vậy vặn hết ga tương ứng đúng tốc độ tối đa và toàn bộ hành trình tay ga được dùng để điều chỉnh dưới giới hạn.
4. **Governor:** nếu tốc độ đo từ FG vượt giới hạn, đầu ra bị giảm với tốc độ 400 ‰/s cho mỗi km/h vượt; khi tốc độ thấp hơn giới hạn 0,5 km/h (trễ), đầu ra được phục hồi với 150 ‰/s. Đầu ra là $\min(target, gov)$.
5. **Ramp:** đầu ra $out$ tiến tới mục tiêu với tốc độ tăng 500 ‰/s (0 → 100 % trong 2 s) và giảm 2500 ‰/s (100 % → 0 trong 0,4 s). Khi phanh, lỗi hoặc INIT, ramp bị bỏ qua và đầu ra về 0 ngay.
6. **Ánh xạ hệ số chu kỳ** (module dừng khi hệ số chu kỳ dưới 10 %):
   $$
   D_{PWM} = \begin{cases} 0 & out < 5\ ‰ \\[2pt] 100 + \left\lfloor \dfrac{out \cdot 900}{1000} \right\rfloor\ ‰ & out \ge 5\ ‰ \end{cases}
   $$

**Ví dụ:** với $v_{max} = 15$ km/h, bảng hiệu chuẩn cho $D_{cap} = 719$ ‰ (71,9 %), suy ra $cap = 688$ ‰. Nếu lệnh ga sau vùng chết là $d = 600$ ‰ thì $target = 412$ ‰ và $D_{PWM} = 100 + 370 = 470$ ‰ (47,0 %). Hình 2.10 biểu diễn hệ số chu kỳ ở trạng thái xác lập theo vị trí tay ga cho bốn giá trị tốc độ tối đa, tính bằng chính các phép tính số nguyên của firmware.

[INSERT IMAGE: images/ch2_duty_mapping.pdf — Hình 2.10. Hệ số chu kỳ PWM xác lập theo vị trí tay ga với các mức tốc độ tối đa 10, 15, 20 và 26 km/h]

### 2.5.4. Sơ đồ luồng một chu kỳ điều khiển

Hình 2.11 là sơ đồ luồng của một chu kỳ tác vụ Control (10 ms). Điểm đáng chú ý là trạng thái chân phanh được đọc lại ngay trước khi ghi hệ số chu kỳ ra TIM3, để tránh trường hợp phanh được bóp trong lúc vòng lặp đang tính toán và giá trị PWM cũ ghi đè lên hành động cắt của ngắt EXTI2.

[INSERT IMAGE: images/ch2_control_cycle_flowchart.pdf — Hình 2.11. Sơ đồ luồng một chu kỳ 10 ms của tác vụ Control]

### 2.5.5. Sơ đồ luồng giải mã tín hiệu FG

Ngắt EXTI trên PC7 gắn nhãn thời gian (độ phân giải 1 µs, TIM5 32 bit) cho mỗi cạnh của FG. Chu kỳ giữa hai cạnh lên cho tốc độ; độ rộng các xung mức thấp và khoảng nghỉ dài cho mã lỗi (Hình 2.12):

* một pha mức thấp dài 120–300 ms được đếm là một xung của mã lỗi; pha mức thấp có độ dài khác (xung tốc độ bình thường) xóa bộ đếm;
* pha mức cao dài 0,8 s đến dưới 1,5 s là bất thường và cũng xóa bộ đếm; pha mức cao ≥ 1,5 s kết thúc một nhóm;
* mã lỗi được xác nhận khi **hai nhóm liên tiếp** có cùng số xung, và được xóa nếu 9 s không còn thấy nhóm nào;
* nếu một chu kỳ điều khiển có hơn 100 cạnh FG (nhiễu, đứt mass), ngắt FG bị che 100 ms và cảnh báo NOISE được ghi nhật ký; tốc độ được coi là 0 nếu 1,5 s không có xung.

Yêu cầu xác nhận hai nhóm giúp tránh nhầm khi bánh xe quay rất chậm (mỗi chu kỳ FG có mức thấp gần 200 ms), trường hợp này đã được kiểm thử tự động (mục 4.2).

[INSERT IMAGE: images/ch2_fg_decoder_flowchart.pdf — Hình 2.12. Sơ đồ luồng giải mã tín hiệu FG (tốc độ và mã lỗi)]

### 2.5.6. Giao thức STM32 – ESP8266 và sơ đồ tuần tự đặt tốc độ tối đa qua web

STM32 (USART2) và ESP8266 (UART0) trao đổi các khung văn bản ASCII ở 115200 8N1:

```text
$<TYPE>,<SEQ>[,<FIELD>]*<CRC16>\r\n
ví dụ:  $CMD,5,MAXSPD,22*0EDD
```

trong đó `<CRC16>` là 4 chữ số hex của CRC-16/CCITT-FALSE tính trên phần nằm giữa `$` và `*`.

**Bảng 2.11.** Các loại khung của giao thức

| Khung | Chiều | Chu kỳ | Nội dung |
|---|---|---|---|
| `$TEL` | STM32 → ESP | 100 ms | Telemetry: trạng thái, nguồn ga, arming, lệnh, đầu ra, hệ số chu kỳ, cap, governor, tốc độ tối đa, tốc độ, vòng/phút, phanh, lỗi, mã lỗi module… |
| `$INF` | STM32 → ESP | 5 s | Thông tin tĩnh: phiên bản firmware, dải tốc độ 10–26 km/h, tần số PWM, số cặp cực, chu vi bánh… |
| `$LOG` | STM32 → ESP | theo sự kiện | Dòng nhật ký |
| `$CMD` | ESP → STM32 | theo sự kiện | Lệnh: `MAXSPD`, `SRC`, `THR`, `PING`, `INFO`, `CON` |
| `$ACK` | STM32 → ESP | trả lời `$CMD` | Mã kết quả (0 = thành công, 1–5 = các lỗi) và văn bản, ví dụ `maxs=15` |

Phía ESP8266 chỉ cho phép một lệnh chờ trả lời tại một thời điểm; nếu không nhận `$ACK` trong 300 ms thì gửi lại với cùng số thứ tự (tối đa 3 lần). Hai phía coi liên kết bị mất nếu không nhận dữ liệu hợp lệ trong 3 s (STM32) hoặc 2 s (ESP8266). Hình 2.13 là sơ đồ tuần tự của ca sử dụng UC9 (đặt tốc độ tối đa trên web), bao gồm cả việc lưu trì hoãn vào EEPROM.

[INSERT IMAGE: images/ch2_sequence_web_maxspeed.pdf — Hình 2.13. Sơ đồ tuần tự đặt tốc độ tối đa từ trang web]

### 2.5.7. Thiết kế giao diện LCD

Giao diện gồm hai màn hình (Hình 2.14): màn hình chính (dashboard) hiển thị trạng thái, tốc độ, giới hạn tốc độ, mức ga và mức đầu ra, các thông số chi tiết và dòng thông báo lỗi/hướng dẫn; màn hình đặt tốc độ tối đa có thanh trượt 10–26 km/h, nút −/+ (bước 1 km/h) và trạng thái lưu EEPROM. Màu của tên trạng thái thay đổi theo trạng thái (ví dụ ARMING và BRAKE màu cam) để người thử nghiệm nhận biết nhanh.

[INSERT IMAGE: images/ch2_lcd_layout.pdf — Hình 2.14. Bố cục giao diện LCD (ảnh render từ mã nguồn giao diện trên máy tính với dữ liệu ở trạng thái đứng yên, không phải ảnh chụp)]

# CHƯƠNG 3. HIỆN THỰC HỆ THỐNG

## 3.1. Môi trường phát triển

**Bảng 3.1.** Công cụ và môi trường phát triển

| Thành phần | Công cụ / phiên bản | Ghi chú |
|---|---|---|
| Cấu hình ngoại vi STM32F407 | STM32CubeMX, file `ebike-SNR8503M.ioc` | Sinh mã khởi tạo trong `Core/` |
| Trình biên dịch | arm-none-eabi-gcc 14.2.1 | |
| Hệ thống build | CMake 4.2 + Ninja, preset `Debug` / `Release` | `cmake --preset Release && cmake --build build/Release` |
| Hệ điều hành thời gian thực | FreeRTOS V10.3.1 (CMSIS-RTOS2), quản lý bộ nhớ `heap_5` | Heap đặt trong SRAM ngoài 512 KB |
| Thư viện đồ họa | LVGL 9.6 | |
| Firmware ESP8266 | PlatformIO, espressif8266@4.2.1, Arduino core, ESPAsyncWebServer 3.12, LittleFS | `pio run -t upload`, `pio run -t uploadfs` |
| Kiểm thử trên máy tính | gcc/g++ trên Linux, `make -C tests/host` | Kiểm thử đơn vị và kiểm thử tương thích giao thức |
| Quản lý mã nguồn | Git | |
| Thiết kế mạch Hệ thống B | Altium Designer (`main.SchDoc`) | |

## 3.2. Firmware trên STM32F407 (Hệ thống A)

### 3.2.1. Tổ chức mã nguồn

Mã nguồn của đồ án nằm trong thư mục `App/` (22 file `.c`, 22 file `.h`, khoảng 5 200 dòng), tách biệt với mã do STM32CubeMX sinh ra (`Core/`) và thư viện bên thứ ba (`Middlewares/`: FreeRTOS, LVGL). Firmware ESP8266 nằm trong `esp8266/` (khoảng 1 300 dòng C++ cùng các file web tĩnh), kiểm thử trên máy tính nằm trong `tests/host/`.

**Bảng 3.2.** Các module của firmware STM32

| Thư mục | Module | Chức năng |
|---|---|---|
| `App/AppMain` | `app_main.c` | Tạo các tác vụ, khởi tạo ứng dụng |
| `App/Board` | `board.c`, `board_callbacks.c` | Lớp truy cập phần cứng của board, phân phối callback ngắt của HAL |
| `App/Common` | `crc16.c`, `app_time.c`, `app_types.c` | CRC-16, đồng hồ µs/ms, kiểu dữ liệu và tên lỗi dùng chung |
| `App/Control` | `control.c`, `speed_cal.c`, `telemetry.c` | Vòng điều khiển 10 ms, máy trạng thái, hiệu chuẩn tốc độ, ảnh chụp telemetry |
| `App/Throttle` | `analog_in.c`, `throttle_out.c` | Đọc ADC (biến trở, tay ga ngoài), xuất PWM TIM3 và cưỡng bức tắt |
| `App/Motor` | `motor_sense.c` | Đo tốc độ và giải mã mã lỗi từ FG, (tùy chọn) đọc Hall |
| `App/Safety` | `safety.c`, `supervisor.c` | Phanh, đánh giá lỗi, giám sát heartbeat và IWDG |
| `App/Settings` | `settings.c` | Cấu hình tốc độ tối đa, lưu EEPROM A/B có CRC |
| `App/Link` | `esp_link.c`, `protocol.c` | Giao thức khung với ESP8266, thực thi lệnh |
| `App/Log` | `log.c`, `log_tx.c`, `console.c` | Vòng đệm nhật ký, gửi RS232, console lệnh |
| `App/GUI` | `gui.c`, `gui_screens.c` | Giao diện LVGL: màn hình chính, màn hình đặt tốc độ tối đa |
| `App/config.h` | — | Toàn bộ tham số cấu hình và các kiểm tra tĩnh (`_Static_assert`) |

### 3.2.2. Khởi động hệ thống

Trình tự khởi động gồm các bước:

1. Khởi tạo HAL, cấu hình xung nhịp 168 MHz (thạch anh 8 MHz, PLL: $8\ \text{MHz}/4 \times 168/2$), khởi tạo các ngoại vi do CubeMX sinh ra.
2. Kiểm tra toàn bộ SRAM ngoài 512 KB (ghi và đọc lại từng từ) và in kết quả `EXTSRAM self-test: PASS/FAIL` ra RS232; vùng này sau đó được khai báo làm heap của FreeRTOS (`heap_5`).
3. Tạo các tác vụ (Bảng 2.6) và khởi động bộ lập lịch. Đầu ra PWM được cưỡng bức ở mức thấp ngay từ khi khởi tạo (`throttle_out_force_off()`); bộ điều khiển ở trạng thái INIT trong 100 ms đầu để các giá trị ADC và FG ổn định, sau đó chuyển sang ARMING.

### 3.2.3. Xuất PWM và cơ chế cắt nhanh

Module `throttle_out.c` tính bộ chia và chu kỳ của TIM3 từ tần số PWM cấu hình (`CFG_PWM_FREQ_HZ = 5000`), sau đó chỉ ghi giá trị so sánh theo đơn vị 0,1 %: `CCR1 = (ARR + 1) * duty / 1000`. Việc cắt PWM khi phanh hoặc lỗi dùng hai biện pháp độc lập: đặt `CCR1 = 0` (có hiệu lực từ chu kỳ PWM sau) và chuyển kênh sang chế độ **"forced inactive"** (có hiệu lực ngay lập tức):

```c
void throttle_out_force_off(void)
{
    /* Two independent measures: compare value 0 (takes effect at the next
     * update event) and "forced inactive" output mode (takes effect now). */
    TIM3->CCR1 = 0U;
    set_oc1m(OC1M_FORCED_INACTIVE);
    s_duty = 0U;
    s_forced = true;
}
```

Ngắt phanh EXTI2 gọi hàm này trực tiếp, trước khi bất kỳ tác vụ nào được chạy:

```c
void safety_brake_isr(void)
{
    if (safety_brake_pin_active()) {
        throttle_out_force_off(); /* immediate, before any task runs */
        s_brake_latched = true;
    }
}
```

Hai hàm chuyển đổi trong vòng điều khiển (vùng chết và ánh xạ hệ số chu kỳ, mục 2.5.3):

```c
static uint16_t apply_deadband(uint16_t demand)
{
    if (demand <= CFG_THROTTLE_DEADBAND_PERMILLE) {
        return 0U;
    }
    return (uint16_t)(((uint32_t)(demand - CFG_THROTTLE_DEADBAND_PERMILLE) * 1000U) /
                      (1000U - CFG_THROTTLE_DEADBAND_PERMILLE));
}

static uint16_t output_to_duty(uint16_t out)
{
    if (out < CFG_OUTPUT_ZERO_PERMILLE) {
        return 0U;
    }
    return (uint16_t)(CFG_PWM_DUTY_MIN_PERMILLE +
                      ((uint32_t)out * (CFG_PWM_DUTY_MAX_PERMILLE - CFG_PWM_DUTY_MIN_PERMILLE)) / 1000U);
}
```

### 3.2.4. Hiệu chuẩn tốc độ và giới hạn tốc độ

Vì SNR8503M chạy vòng hở, quan hệ giữa hệ số chu kỳ và tốc độ được đo trực tiếp trên bàn thử và lưu thành bảng trong `App/config.h`. Mỗi điểm là cặp {hệ số chu kỳ (‰), tốc độ (0,1 km/h)}, đo khi bánh xe không chạm đất và tốc độ đã ổn định (đọc trên LCD):

```c
#define CFG_SPEED_CAL_TABLE  {     \
        { 445U,  55U },  /* 44.5 % ->  5.5 km/h */ \
        { 620U, 114U },  /* 62.0 % -> 11.4 km/h */ \
        { 790U, 176U },  /* 79.0 % -> 17.6 km/h */ \
        {1000U, 256U },  /* 100 %  -> 25.6 km/h */ \
    }
```

Hàm `speed_cal_duty_for_speed()` tìm đoạn của bảng chứa tốc độ cần tra và nội suy tuyến tính (có làm tròn); ngoài phạm vi bảng thì ngoại suy bằng đoạn đầu hoặc đoạn cuối và kẹp trong khoảng 10–100 %. Với tốc độ $v$ nằm giữa hai điểm $(D_i, v_i)$ và $(D_{i+1}, v_{i+1})$:

$$
D_{cap}(v) = D_i + \frac{(v - v_i)(D_{i+1} - D_i)}{v_{i+1} - v_i}
$$

Hàm `speed_cal_table_valid()` kiểm tra bảng tăng dần ở cả hai cột; nếu bảng sai, giới hạn bị đặt về 0 (không cho chạy ở tốc độ không xác định). Quy trình hiệu chuẩn [TODO: bổ sung điện áp nguồn lúc đo và ngày đo]:

1. Nâng bánh xe khỏi mặt đất, nguồn 48 V giới hạn dòng, nguồn ga là biến trở VR1, đặt tốc độ tối đa ở mức cao nhất.
2. Tăng VR1 tới một số mức, chờ tốc độ ổn định, ghi hệ số chu kỳ (trên LCD hoặc lệnh `status`) và tốc độ đọc trên LCD.
3. Nhập các cặp giá trị vào `CFG_SPEED_CAL_TABLE` (tăng dần), biên dịch và nạp lại.
4. Kiểm tra lại: đặt giới hạn 10/15/20 km/h, vặn hết ga, tốc độ xác lập không vượt giới hạn.

Bộ governor (mục 2.5.3) bổ sung cho bảng hiệu chuẩn: nếu tốc độ đo từ FG vượt giới hạn (ví dụ do điện áp nguồn cao hơn lúc hiệu chuẩn), đầu ra được giảm dần cho tới khi tốc độ về dưới giới hạn.

### 3.2.5. Đo tốc độ từ FG, trích tín hiệu Hall và hiệu chuẩn bánh xe

Từ chu kỳ FG $T_{FG}$ (µs) đo được bằng nhãn thời gian TIM5, firmware tính tốc độ động cơ và tốc độ xe bằng số nguyên 64 bit:

```c
const uint64_t rpm  = 60000000ULL / ((uint64_t)eff * CFG_MOTOR_POLE_PAIRS);
const uint64_t dkmh = (3600000ULL * CFG_WHEEL_CIRCUMFERENCE_MM) /
                      ((uint64_t)eff * CFG_MOTOR_POLE_PAIRS * CFG_MOTOR_GEAR_RATIO_X100);
```

tương ứng với các công thức:

$$
n = \frac{60 \cdot 10^6}{T_{FG}\, p}, \qquad v_{[0{,}1\ \text{km/h}]} = \frac{3{,}6 \cdot 10^6 \cdot C_{mm}}{T_{FG}\; p\; g_{\times 100}}
$$

với $p = 26$ cặp cực, $C = 1200$ mm, $g_{\times 100} = 100$ (truyền động trực tiếp 1:1). Hai thông số của bánh xe được xác định như sau:

* **Số cặp cực** $p$: lệnh console `fg` in số cạnh lên của FG kể từ khi khởi động. Quay bánh xe bằng tay đúng 10 vòng (lấy van săm làm mốc), hiệu số đọc được trước và sau chia cho 10 bằng $p \times$ tỉ số truyền; kết quả cho $p = 26$ với động cơ truyền động trực tiếp. [TODO: ghi lại số cạnh đếm được ở từng lần đo]
* **Chu vi bánh xe**: lốp 14 × 2,50 (ETRTO 64-254), lấy chiều cao lốp xấp xỉ bằng bề rộng 64 mm:
  $$
  C \approx \pi\,(d_{vành} + 2h) = \pi\,(254 + 2 \cdot 64) \approx 1200\ \text{mm}
  $$

Chu vi ước lượng theo kích thước danh định có thể sai lệch vài phần trăm so với chu vi lăn thực tế (phụ thuộc áp suất lốp và tải). [TODO: nếu có điều kiện, đo chu vi lăn thực tế bằng cách lăn bánh xe một vòng trên mặt phẳng và so sánh]

**Trích tín hiệu Hall (tùy chọn).** Khi bật `CFG_HALL_TAP_ENABLE`, firmware đọc thêm ba tín hiệu Hall H1–H3 của động cơ qua PG12–PG14 (P11-2, P11-4, P11-7; mỗi dây qua bộ chia 47 kΩ / 100 kΩ như FG). Ngắt EXTI ở cả hai cạnh ghi lại mã Hall và nhãn thời gian 1 µs của mỗi lần đổi mã. Từ khoảng thời gian của 6 lần đổi mã gần nhất, tức một chu kỳ điện $T_e$, tốc độ động cơ được tính độc lập với FG:

$$
n_{Hall} = \frac{60 \cdot 10^6}{T_e\,[\mu s]\; p}
$$

Mã Hall được hiển thị trên LCD ("ok" hoặc "ERR") và được gửi lên web trong khung `$TEL`. Nếu mã 000 hoặc 111 kéo dài quá 200 ms, firmware ghi nhật ký và bật cờ cảnh báo HALL; cờ này chỉ cắt đầu ra khi bật thêm `CFG_HALL_FAULT_CUTS`. Ngắt Hall có cơ chế chống nhiễu giống FG: quá 200 cạnh trong một chu kỳ điều khiển thì tạm che ngắt 100 ms. Trong phiên bản hiện tại chức năng này **đang tắt** (LCD hiển thị "n/a") và testboard P11 chưa lắp ba bộ chia tương ứng, nên Hệ thống A chưa giám sát trực tiếp cảm biến Hall.

### 3.2.6. An toàn: phanh, kích hoạt đầu ra và giám sát

* **Phanh:** ngắt EXTI2 cưỡng bức PWM về 0 ngay (mục 3.2.3). Tác vụ Control duy trì trạng thái BRAKE cho tới khi nhả phanh liên tục 50 ms; sau đó bộ điều khiển trở về ARMING và chỉ chạy lại khi tay ga về 0 trong 200 ms.
* **Kích hoạt đầu ra (arming):** tránh việc động cơ tự quay khi vừa cấp nguồn mà tay ga đang ở vị trí khác 0, hoặc khi đổi nguồn ga.
* **Đánh giá lỗi:** các lỗi gây cắt đầu ra gồm THR (tay ga ngoài ngoài dải), MOD (module SNR8503M báo lỗi qua FG), ADC, LINK (chỉ khi dùng ga từ xa – tính năng đang tắt) và UV/OV/OC (chỉ khi bật đo điện áp pin và dòng – đang tắt trong bản build này). Lỗi HALL/NOISE chỉ là cảnh báo; WDT/EEP là thông tin.
* **Giám sát (Supervisor):** mỗi tác vụ được giám sát phải "đập nhịp" (heartbeat) định kỳ; Supervisor kiểm tra mỗi 20 ms và chỉ nạp lại IWDG khi mọi tác vụ đều đúng hạn. Khi một tác vụ quá hạn (Control: 100 ms; các tác vụ khác: 3 s), Supervisor cắt PWM ngay, ghi nhật ký lỗi, giữ PWM ở mức thấp khoảng 100 ms để nhật ký kịp gửi đi rồi chủ động khởi động lại vi điều khiển và lưu bản ghi sự cố. Nếu chính Supervisor bị treo, IWDG (khoảng 1 s) khởi động lại vi điều khiển. Nguyên nhân khởi động lại được in ra khi khởi động, gửi lên web trong khung `$INF` và xem lại được bằng lệnh `crash`.

### 3.2.7. Lưu cấu hình vào EEPROM

Tốc độ tối đa được lưu trong EEPROM AT24C512 (I2C1, địa chỉ 0xA0) dưới dạng bản ghi gồm: mã nhận dạng (magic), phiên bản, số thứ tự `seq`, tốc độ tối đa, nguồn ga và CRC-16. Hai vị trí A (0x0100) và B (0x0180) được ghi **luân phiên**: khi khởi động, bản ghi hợp lệ có `seq` lớn hơn được dùng; khi lưu, bản ghi mới được ghi đè lên vị trí cũ hơn, sau đó đọc lại và so sánh. Nhờ vậy nếu mất điện giữa lúc ghi thì bản ghi còn lại vẫn hợp lệ. Việc ghi được trì hoãn 1,5 s sau lần thay đổi cuối cùng (tác vụ Service) để tránh ghi liên tục khi người dùng giữ nút +/−. Nguồn ga không được khôi phục khi khởi động (`CFG_PERSIST_SOURCE = 0`): hệ thống luôn khởi động với biến trở VR1 để an toàn.

Lịch sử phát triển ghi nhận một lỗi đã được sửa ở chức năng này: khi đặt tốc độ tối đa từ trang web, giá trị không được lưu vào EEPROM (commit `0ded1b2`, ngày 06/12/2026).

### 3.2.8. Module Wi-Fi ESP8266 và trang web

Firmware ESP8266 tạo điểm truy cập Wi-Fi `EBIKE-SNR8503M`; trang web được phục vụ tại `http://192.168.4.1/` từ hệ thống file LittleFS (các file tĩnh nén gzip). Do Arduino core cho ESP8266 không có FreeRTOS, firmware được chia thành các tác vụ hợp tác (cooperative), không chặn, nối với nhau bằng hàng đợi có giới hạn:

* **UartRxTask:** nhận khung từ STM32, kiểm tra CRC, phân loại `$TEL`/`$INF`/`$LOG`/`$ACK`.
* **TelemetryCache, LogStream:** lưu ảnh chụp telemetry mới nhất và lịch sử nhật ký.
* **CmdTxTask:** gửi `$CMD`, chờ `$ACK` (300 ms, 3 lần thử), gửi `PING` duy trì liên kết mỗi 1 s.
* **WebTask:** máy chủ web bất đồng bộ với các điểm cuối `GET /api/state`, `GET /api/log`, `POST /api/maxspeed`, `POST /api/console` và luồng sự kiện `GET /events` (SSE, các sự kiện `tel`, `log`, `cmd`).

Giá trị tốc độ tối đa gửi từ web được ESP8266 kiểm tra trong khoảng `smin..smax` lấy từ khung `$INF` (10–26 km/h) và được STM32 kiểm tra lại một lần nữa trước khi áp dụng (Hình 2.13).

[TODO: chèn ảnh chụp màn hình trang web trên điện thoại – ảnh A-18]

### 3.2.9. Giao diện LCD

Giao diện được xây dựng bằng LVGL 9.6 (tác vụ GUI_Task, chu kỳ 100 ms), hiển thị trên LCD 240 × 320 qua FSMC, dữ liệu điểm ảnh được đẩy bằng DMA2 Stream1; cảm ứng điện trở dùng XPT2046. Bố cục được trình bày ở Hình 2.14. Các giá trị chưa được đo trong bản build hiện tại (Hall, điện áp pin, dòng điện) hiển thị là `n/a` hoặc `--`.

### 3.2.10. Console RS232 và nhật ký

Console trên USART1 (115200 8N1) và cũng có thể dùng từ trang web (`POST /api/console`) hỗ trợ các lệnh:

**Bảng 3.3.** Lệnh console

| Lệnh | Chức năng |
|---|---|
| `help` (`h`, `?`) | Liệt kê lệnh |
| `status` (`s`) | In trạng thái: tốc độ, hệ số chu kỳ, nguồn ga, lỗi… |
| `max <km/h>` | Đặt tốc độ tối đa (10–26) |
| `src <pot\|ext\|remote>` | Chọn nguồn ga |
| `fg` | Đếm xung FG (dùng để hiệu chuẩn số cặp cực) |
| `tasks` | Liệt kê tác vụ, mức ưu tiên và vùng ngăn xếp còn trống nhỏ nhất (high-water mark) |
| `crash` | In bản ghi sự cố của lần khởi động lại trước (nếu có) |
| `reboot` | Khởi động lại vi điều khiển; bị từ chối khi đang có lệnh PWM khác 0 |

Mỗi dòng nhật ký có nhãn thời gian, mức (E/W/I), nhóm (ví dụ `MOT`, `SET`, `SAFE`) và nội dung; vòng đệm giữ 48 dòng gần nhất, mỗi dòng tối đa 100 ký tự.

### 3.2.11. Các tham số cấu hình chính

**Bảng 3.4.** Tham số chính trong `App/config.h` (bản build hiện tại)

| Tham số | Giá trị | Ý nghĩa |
|---|---|---|
| `CFG_PWM_FREQ_HZ` | 5000 | Tần số PWM lệnh (module chấp nhận 1–20 kHz) |
| `CFG_PWM_DUTY_MIN/MAX_PERMILLE` | 100 / 1000 | Hệ số chu kỳ nhỏ nhất/lớn nhất khi chạy [TODO: xác nhận lại ngưỡng khởi động thực tế của module – trong mã đánh dấu "TODO(verify)"] |
| `CFG_THROTTLE_DEADBAND_PERMILLE` | 30 | Vùng chết tay ga 3 % |
| `CFG_ARM_ZERO_TIME_MS` | 200 | Thời gian ga về 0 để kích hoạt đầu ra |
| `CFG_RAMP_UP/DOWN_PERMILLE_PER_S` | 500 / 2500 | Tốc độ thay đổi đầu ra |
| `CFG_MAX_SPEED_MIN/MAX/DEFAULT_KMH` | 10 / 26 / 15 | Dải và giá trị mặc định của giới hạn tốc độ |
| `CFG_LIMIT_MODE` | SCALE | Hết ga = tốc độ giới hạn |
| `CFG_GOV_*` | 400 ‰/(km/h·s), 150 ‰/s, 0,5 km/h | Governor: tốc độ giảm, tốc độ phục hồi, độ trễ |
| `CFG_MOTOR_POLE_PAIRS` | 26 | Số cặp cực (đo bằng lệnh `fg`) |
| `CFG_WHEEL_CIRCUMFERENCE_MM` | 1200 | Chu vi bánh 14 × 2,50 |
| `CFG_MOTOR_GEAR_RATIO_X100` | 100 | Truyền động trực tiếp [TODO: xác nhận động cơ không có hộp số] |
| `CFG_FG_TIMEOUT_MS` | 1500 | Không có xung FG quá thời gian này thì tốc độ = 0 |
| `CFG_EXT_THR_MIN/MAX_MV` | 1100 / 3900 | Dải điện áp tay ga ngoài ứng với 0–100 % |
| `CFG_BATT_SENSE_ENABLE`, đo dòng | 0 | Chưa đo điện áp pin và dòng điện |
| `CFG_HALL_TAP_ENABLE` | 0 | Không trích tín hiệu Hall về STM32 |
| `CFG_HALL_FAULT_CUTS` | 0 | Mã Hall không hợp lệ chỉ gây cảnh báo, không cắt đầu ra |
| `CFG_PERSIST_SOURCE` | 0 | Luôn khởi động với nguồn ga VR1 |
| `CFG_SETTINGS_SAVE_DELAY_MS` | 1500 | Trì hoãn ghi EEPROM |
| `CFG_WDG_CONTROL_TIMEOUT_MS` / `CFG_WDG_TASK_TIMEOUT_MS` | 100 / 3000 | Thời hạn heartbeat |

Một số tài liệu trong thư mục `docs/` (FIRMWARE.md, BRINGUP.md, PROTOCOL.md) còn ghi các giá trị cũ (dải tốc độ 10–35 km/h, 23 cặp cực, chu vi 1590 mm) từ trước lần hiệu chuẩn bánh xe; báo cáo này dùng các giá trị trong mã nguồn hiện tại. [TODO: cập nhật lại các tài liệu trong `docs/` cho thống nhất]

## 3.3. Kết nối module SNR8503M với cấu hình mặc định

Module SNR8503M được dùng **nguyên cấu hình xuất xưởng**, không nạp lại firmware và không dùng giao tiếp UART của module: điều khiển vòng hở, Hall 120°, chiều quay theo chân CW/CCW, lệnh tốc độ qua chân VSP/PWM. Bảng 3.5 tổng hợp các kết nối.

**Bảng 3.5.** Kết nối của module SNR8503M trong Hệ thống A

| Nhóm | Chân module | Nối tới | Ghi chú |
|---|---|---|---|
| Nguồn | 5 (VCC), 1 (GND) | Bench supply 48 V, giới hạn dòng ≤ 2 A | [TODO: tiết diện dây nguồn; có/không có cầu chì nối tiếp] |
| Động cơ | 2, 3, 4 (U, V, W) | Ba dây pha của động cơ moay-ơ | [TODO: thứ tự màu dây pha đã dùng] |
| Hall | 12–16 (GND, H3, H2, H1, 5V) | Bộ dây Hall 5 sợi của động cơ | [TODO: thứ tự màu dây Hall đã dùng] |
| Điều khiển | 6 (GND) | P11-10 (GND của board STM32) | Đất chung bắt buộc |
| | 8 (VSP/PWM) | Ngõ ra tầng 2 × 2N3904 trên testboard P11 | 0/5 V, 5 kHz |
| | 9 (FG) | Bộ chia 47 kΩ / 100 kΩ → PC7 | |
| | 7 (5V) | Để trống | Không dùng để cấp nguồn |
| | 11 (CW/CCW) | [TODO: hở (CW) hay nối GND (CCW)] | Chỉ thay đổi khi đã tắt nguồn |

**Xác định thứ tự dây Hall – pha.** Bảng chuyển mạch trong firmware của module chỉ đúng khi thứ tự dây Hall và thứ tự dây pha khớp nhau. Theo hướng dẫn của nhà sản xuất [1]: nối năm dây Hall trước (phân biệt đúng hai dây nguồn Hall với ba dây tín hiệu) và giữ nguyên; đặt nguồn ở điện áp thấp, giới hạn dòng nhỏ; sau đó lần lượt thử sáu cách hoán vị ba dây pha vào U, V, W. Chỉ một trong sáu tổ hợp làm động cơ quay êm. Các tổ hợp sai biểu hiện bằng việc động cơ không khởi động, rung giật hoặc khó khởi động, hoặc module chuyển sang bảo vệ quá dòng hay kẹt rotor. [TODO: ghi lại tổ hợp dây đã dùng và cách xác định: theo màu dây chuẩn của động cơ hay thử sáu tổ hợp]

Trình tự cấp nguồn được áp dụng: cấp nguồn cho board STM32 trước (đầu ra PWM ở mức thấp, LCD hiển thị ARMING/READY), sau đó mới cấp 48 V cho module; ở trạng thái chờ, LED của module nháy 1 Hz và FG ở mức thấp. Khi tắt thì làm ngược lại. Vì dòng tiêu thụ khi bánh xe quay tự do nhỏ hơn nhiều so với 5 A, module không cần tản nhiệt cưỡng bức theo khuyến cáo của nhà sản xuất [1].

[INSERT IMAGE: ảnh thực tế A-07 (xem HUONG_DAN_CHUP_ANH.md) — Hình 3.1. Kết nối nguồn, pha, Hall và cổng điều khiển của module SNR8503M]

## 3.4. Chế tạo testboard P11

[TODO: mô tả vật liệu – board đục lỗ hay PCB; kích thước; loại đầu nối cắm vào header P11 (2 × 5, bước 2,54 mm) và đầu nối ra module/tay ga]

**Bảng 3.6.** Danh sách linh kiện testboard P11 (theo thiết kế ở Hình 2.5)

| Khối | Linh kiện | Số lượng |
|---|---|---|
| PWM out | Transistor NPN 2N3904 | 2 |
| | Điện trở 10 kΩ (kéo xuống PC6, collector Q1, base Q2) | 3 |
| | Điện trở 4,7 kΩ (base Q1, collector Q2) | 2 |
| | Điện trở 100 Ω (nối tiếp ngõ ra) | 1 |
| FG in | Điện trở 47 kΩ, 100 kΩ | 1 + 1 |
| Tay ga ngoài | Điện trở 10 kΩ, 15 kΩ; tụ 100 nF | 1 + 1 + 1 |
| Cơ khí | Header cái 2 × 5 cắm vào P11, đầu nối dây ra module và tay ga | [TODO] |

Các bước chế tạo và kiểm tra:

1. Bố trí linh kiện theo ba khối riêng, đường GND chung ngắn; đánh dấu chân P11-1 để tránh cắm ngược.
2. Hàn linh kiện, kiểm tra mối hàn và chân transistor (thứ tự E-B-C của 2N3904 kiểu TO-92).
3. Dùng VOM kiểm tra trước khi cắm: không ngắn mạch +5 V – GND; điện trở giữa các điểm đúng giá trị thiết kế; PC6 – GND khoảng 10 kΩ.
4. Cắm testboard vào board STM32 khi chưa nối module, cấp nguồn board và dùng oscilloscope kiểm tra: PC6 là PWM 0/3,3 V, ngõ ra tầng transistor là PWM 0/5 V cùng pha; khi nhấn RESET hoặc đang nạp firmware, ngõ ra ở mức thấp.
5. Nối module SNR8503M (chưa cấp 48 V) và kiểm tra lại các mức điện áp, sau đó mới tiến hành các bước thử ở Chương 4.

[INSERT IMAGE: ảnh thực tế A-05 và A-06 (xem HUONG_DAN_CHUP_ANH.md) — Hình 3.2. Testboard P11: (a) mặt linh kiện; (b) mặt hàn]

[INSERT IMAGE: ảnh thực tế A-04 (xem HUONG_DAN_CHUP_ANH.md) — Hình 3.3. Testboard P11 cắm trên board STM32F407ZGT6]

## 3.5. Testboard lớn của Hệ thống B (đang phát triển)

### 3.5.1. Các phần việc đã hoàn thành

* Thiết kế sơ đồ nguyên lý đầy đủ (Hình 2.6) gồm khối nguồn, vi điều khiển, ba nửa cầu, đo dòng, điều hòa tín hiệu vào.
* Hàn hoàn chỉnh testboard. [TODO: ghi thời điểm hoàn thành và các thay đổi so với sơ đồ, nếu có]
* Cấp điện thử: **bánh xe chưa quay**. [TODO: mô tả chính xác hiện tượng quan sát được khi cấp điện: các LED, dòng tiêu thụ trên bench supply, nhiệt độ linh kiện, động cơ có rung/kêu hay hoàn toàn đứng yên, firmware đang nạp cho Blue Pill]

[INSERT IMAGE: ảnh thực tế B-01 và B-02 (xem HUONG_DAN_CHUP_ANH.md) — Hình 3.4. Testboard Hệ thống B sau khi hàn: (a) mặt linh kiện; (b) mặt hàn và đường mạch công suất]

### 3.5.2. Firmware dự kiến cho STM32F103

Kho mã nguồn hiện tại chưa chứa firmware cho Hệ thống B. [TODO: nếu đã có chương trình thử nghiệm cho Blue Pill, mô tả ngắn và đưa vào kho mã] Firmware dự kiến gồm các phần:

* **Đọc Hall:** ba ngõ vào PB6–PB8 (TIM4) với ngắt khi có cạnh, hoặc chế độ giao tiếp cảm biến Hall của timer (XOR ba ngõ vào để đo khoảng thời gian giữa hai lần đổi mã, phục vụ tính tốc độ).
* **Kế thừa từ Hệ thống A:** phần đọc mã Hall, phát hiện mã 000/111 và tính tốc độ từ 6 lần đổi mã đã có trong chức năng trích Hall của Hệ thống A (`App/Motor/motor_sense.c`) và có thể dùng lại.
* **Bảng chuyển mạch:** ánh xạ mã Hall → (pha PWM, pha nối âm, pha hở), xác định bằng thực nghiệm ở điện áp thấp và so sánh với Hệ thống A.
* **Tạo tín hiệu cho IR2104:** TIM1 tạo PWM trên kênh IN của pha dẫn; các kênh nối với $\overline{SD}$ và các kênh IN còn lại ở chế độ cưỡng bức mức, được nạp trước và cập nhật đồng thời bằng sự kiện COM của TIM1 khi đổi bước. Hệ số chu kỳ tối đa được giới hạn dưới 100 % để tụ bootstrap được nạp lại (mục 1.3.3).
* **Bảo vệ:** đọc dòng qua PB0, cắt ($\overline{SD}$ = 0 cả ba pha) khi quá ngưỡng, khi phanh hoặc khi mã Hall không hợp lệ (000/111).
* **Lớp điều khiển:** dùng lại logic của Hệ thống A (arming, ramp, giới hạn tốc độ, máy trạng thái).

```c
/* Pseudo code: one commutation step for a valid Hall code h (1..6). */
typedef struct { uint8_t pwm_phase, low_phase, float_phase; } step_t;
static const step_t k_step[8] = { /* filled from the measured Hall table */ };

void commutate(uint8_t h, uint16_t duty)
{
    if (h == 0 || h == 7) { all_sd_low(); return; }     /* invalid Hall code */
    const step_t s = k_step[h];
    preload_phase(s.float_phase, SD_LOW,  IN_LOW);       /* both switches off */
    preload_phase(s.low_phase,   SD_HIGH, IN_LOW);       /* low side on       */
    preload_phase(s.pwm_phase,   SD_HIGH, IN_PWM(duty)); /* PWM, IR2104 adds dead time */
    tim1_generate_com_event();                           /* apply all at once */
}
```

### 3.5.3. Kế hoạch đưa testboard vào hoạt động

Để xác định nguyên nhân bánh xe chưa quay mà không làm hư hỏng linh kiện, việc gỡ lỗi được lên kế hoạch theo từng giai đoạn; mỗi giai đoạn chỉ được thực hiện khi giai đoạn trước đạt (Hình 3.5). Đây là **kế hoạch**, không phải kết quả.

[INSERT IMAGE: images/ch3_systemB_bringup_plan.pdf — Hình 3.5. Kế hoạch đưa testboard Hệ thống B vào hoạt động theo giai đoạn]

**Bảng 3.7.** Các phép đo dự kiến cho từng giai đoạn

| Giai đoạn | Phép đo | Dụng cụ | Tiêu chí đạt |
|---|---|---|---|
| 0. Kiểm tra khi chưa cấp điện | Điện trở VBAT_POWER – POWER_GND, các nguồn logic – GND; cổng – nguồn của Q1–Q6; thông mạch F2, NT1 | VOM | Không ngắn mạch; cổng – nguồn ≈ 10 kΩ |
| 1. Chỉ nguồn logic (tháo F2) | Điện áp 12 V, 5 V, 3,3 V; nạp được Blue Pill qua SWD | VOM, bench supply giới hạn dòng thấp | 12,15 V ± 5 %, 5 V ± 5 %, 3,3 V ± 3 %; dòng nhỏ |
| 2. Ngõ vào | Quay bánh bằng tay: mã Hall tại PB6–PB8; mức tay ga, phanh | VOM, (oscilloscope) | Đủ 6 mã hợp lệ, không có 000/111 |
| 3. Driver, chưa cấp nguồn công suất | Tại HO và LO của từng IR2104 với các tổ hợp $\overline{SD}$/IN tĩnh; HO–VS ngay sau khi chuyển IN lên 1 (hoặc khi IN là PWM) | Oscilloscope 1 kênh | Đúng bảng logic; HO–VS ≈ 12 V trừ sụt áp D4, giảm dần nếu giữ IN = 1 (mục 1.3.3) |
| 4. Một nhánh, điện áp thấp | PWM một nhánh với tải điện trở, nguồn 12–24 V giới hạn 0,3–0,5 A | Oscilloscope, bench supply | Điện áp pha theo PWM; không có dòng khi cả hai khóa tắt |
| 5. Sáu bước với Hall, bánh không chạm đất | Bảng Hall – cặp pha, chiều quay, dòng nguồn | Bench supply, VOM | Quay êm; dòng thấp hơn nhiều so với giới hạn |
| 6. Nâng lên 48 V / 2 A | Nhiệt độ MOSFET, điện áp I_sense, cắt khi phanh | VOM, (nhiệt kế) | Ổn định, không quá nhiệt |
| 7. Chuyển lớp điều khiển của Hệ thống A | Các phép thử chức năng như Hệ thống A | Như Chương 4 | Như Chương 4 |

Một số điểm cần kiểm tra trước tiên (đây là các **giả thuyết** cần xác minh, chưa phải kết luận): đầu ra của các mạch nguồn XL7015/XL1509 và điều kiện chân EN/ON-OFF theo datasheet; chiều lắp MOSFET, diode bootstrap, diode SS14; logic $\overline{SD}$/IN mà firmware đang xuất; việc nạp tụ bootstrap (nhánh dưới có được bật trước hay không); thứ tự nối Hall – pha so với bảng chuyển mạch; cầu chì F2 và điểm nối đất NT1.

[INSERT IMAGE: ảnh thực tế B-03 (xem HUONG_DAN_CHUP_ANH.md) — Hình 3.6. Đo các nguồn logic của testboard Hệ thống B bằng VOM]

# CHƯƠNG 4. KẾT QUẢ VÀ KIỂM THỬ

Chương này chỉ trình bày kết quả của **Hệ thống A**. Hệ thống B đã được hàn hoàn chỉnh nhưng khi cấp điện bánh xe chưa quay; hệ thống này đang trong quá trình gỡ lỗi theo kế hoạch ở mục 3.5.3 và chưa có kết quả để đánh giá.

## 4.1. Kết quả hiện thực theo phần cứng và phần mềm

### 4.1.1. Phần cứng của Hệ thống A

Các thành phần phần cứng đã được hiện thực và lắp đặt trên bàn thử:

* Board STM32F407ZGT6 nạp firmware của đồ án, sử dụng LCD cảm ứng, module ESP-12E, cổng RS232 và EEPROM trên board.
* Testboard P11 gồm tầng PWM out hai transistor 2N3904, bộ chia áp FG và bộ chia áp tay ga ngoài (mục 3.4).
* Module SNR8503M với cấu hình mặc định, nối với động cơ moay-ơ (ba pha và bộ dây Hall) và nguồn bench supply 48 V giới hạn dòng (mục 3.3).
* Bánh xe được nâng khỏi mặt đất và cố định trên giá thử.

[INSERT IMAGE: ảnh thực tế A-01 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.1. Toàn cảnh bàn thử Hệ thống A với bánh xe được nâng khỏi mặt đất]

[INSERT IMAGE: ảnh thực tế A-15 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.2. Màn hình LCD thực tế khi bánh xe đang quay (trạng thái DRIVE)]

### 4.1.2. Phần mềm của Hệ thống A

Tất cả các chức năng trong Bảng 2.2 đã được hiện thực trong firmware. Bảng 4.1 là kết quả biên dịch bản Release (arm-none-eabi-gcc 14.2.1): bản build không có lỗi và không có cảnh báo.

**Bảng 4.1.** Mức sử dụng bộ nhớ của firmware STM32 (bản Release)

| Vùng nhớ | Dung lượng | Sử dụng | Tỉ lệ | Nội dung chính |
|---|---|---|---|---|
| Flash | 1024 KiB | 419 100 B (≈ 409,3 KiB) | ≈ 40,0 % | Mã chương trình 289 184 B, hằng số 129 288 B (font, ảnh và bảng của LVGL…) |
| SRAM chính | 128 KiB | 37 220 B (≈ 36,3 KiB) | ≈ 28,4 % | Biến tĩnh, ngăn xếp tác vụ tĩnh, bộ đệm |
| CCM RAM | 64 KiB | 44 B | < 0,1 % | |
| SRAM ngoài (FSMC) | 512 KiB | 512 KiB | 100 % (dành trước) | Toàn bộ dùng làm heap của FreeRTOS (`heap_5`) |

[TODO: mức sử dụng heap thực tế lúc chạy (ví dụ giá trị nhỏ nhất của vùng heap còn trống) và kích thước firmware ESP8266 từ `pio run`]

Kết quả kiểm thử tự động trên máy tính được trình bày ở mục 4.3.1.

[INSERT IMAGE: ảnh thực tế A-19 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.3. Nhật ký khởi động và lệnh `status` trên terminal RS232]

### 4.1.3. Hệ thống B

Testboard Hệ thống B đã được thiết kế và hàn hoàn chỉnh, nhưng chưa vận hành được (bánh xe chưa quay khi cấp điện). Các phần việc đã làm, firmware dự kiến và kế hoạch gỡ lỗi được trình bày ở mục 3.5; báo cáo không đưa ra kết quả đo của hệ thống này.

## 4.2. Kiểm thử hệ thống

### 4.2.1. Phương pháp kiểm thử

Việc kiểm thử Hệ thống A được thực hiện ở ba mức:

1. **Kiểm thử tự động trên máy tính (host test):** các module không phụ thuộc phần cứng (hiệu chuẩn tốc độ, giao thức, CRC, đo tốc độ và giải mã lỗi FG, chống nhiễu FG) được biên dịch bằng gcc và chạy với tín hiệu FG mô phỏng; kiểm thử tương thích dùng chính mã C của STM32 để tạo khung và mã C++ của ESP8266 để phân tích khung (và ngược lại với `$CMD`).
2. **Kiểm thử từng khối phần cứng:** đo các mức điện áp và dạng sóng tại các điểm đo của testboard P11 bằng VOM và oscilloscope, trước khi nối module và động cơ.
3. **Kiểm thử chức năng hộp đen** theo các ca sử dụng: thao tác tay ga, phanh, LCD, web, console và quan sát đáp ứng (trạng thái trên LCD, dạng sóng PWM, tốc độ bánh xe, dòng điện trên bench supply).

Các phép thử phần cứng được tiến hành theo trình tự tăng dần mức rủi ro (mục 4.2.4), mỗi bước chỉ tiến hành khi bước trước đạt.

### 4.2.2. Công cụ kiểm thử

**Bảng 4.2.** Công cụ kiểm thử

| Công cụ | Thông số / phiên bản | Mục đích |
|---|---|---|
| Đồng hồ vạn năng (VOM) | [TODO: hãng, model] | Điện áp nguồn, mức logic tĩnh, điện áp trung bình PWM, kiểm tra thông mạch và ngắn mạch |
| Oscilloscope 1 kênh | [TODO: hãng, model, băng thông, tốc độ lấy mẫu] | Dạng sóng PWM (tần số, hệ số chu kỳ, biên độ), tín hiệu FG và tín hiệu Hall |
| Nguồn DC bench supply | 48 V / 2 A, [TODO: hãng, model] | Cấp nguồn cho module SNR8503M với giới hạn dòng |
| Nguồn cho board STM32 | [TODO: adapter 12 V hay mạch hạ áp từ 48 V] | |
| Máy tính + bộ chuyển USB – RS232 | [TODO: phần mềm terminal] | Console, nhật ký, lệnh `status`, `fg`, `tasks` |
| Điện thoại / laptop | Trình duyệt web, Wi-Fi `EBIKE-SNR8503M` | Kiểm thử trang web, SSE, đặt tốc độ tối đa |
| Bộ kiểm thử host | gcc/g++, `make -C tests/host` | Kiểm thử tự động |

Hạn chế của oscilloscope một kênh là không quan sát được đồng thời hai tín hiệu, nên không đo trực tiếp được độ trễ giữa hai tín hiệu (ví dụ từ lúc bóp phanh đến lúc PWM tắt, hoặc độ trễ của tầng transistor). Các phép đo được thực hiện tuần tự tại từng điểm đo với cùng một điều kiện (cùng vị trí tay ga), và đáp ứng thời gian của phanh được đánh giá định tính (PWM tắt ngay khi bóp phanh) kết hợp với lập luận từ thiết kế (cắt PWM trong ngắt EXTI2).

**Bảng 4.3.** Các điểm đo trên Hệ thống A

| Điểm đo | Vị trí | Tín hiệu mong đợi |
|---|---|---|
| TP1 | PC6 (P11-6) | PWM 5 kHz, 0/3,3 V |
| TP2 | Chân 8 VSP/PWM của SNR8503M | PWM 5 kHz, 0/≈ 5 V, cùng pha và cùng hệ số chu kỳ với TP1 |
| TP3 | Chân 9 FG của SNR8503M | Xung 0/5 V, tần số tỉ lệ tốc độ; mức thấp khi đứng yên |
| TP4 | PC7 (P11-8) | Như TP3, biên độ ≈ 3,4 V |
| TP5 | P11-9 | +5 V |
| TP6 | Dây tín hiệu tay ga và PC3 (P11-5) | $V_{PC3} = 0{,}6\,V_{thr}$ |
| TP7 | VCC – GND của module | 48 V (bench supply) |
| TP8 | Dây tín hiệu Hall H1, H2, H3 tại cổng Hall của SNR8503M (chân 15, 14, 13; GND chân 12) | Mức 0 / ≈ 5 V; khi quay bánh xe bằng tay, mỗi dây có 26 chu kỳ trong một vòng bánh xe |

[INSERT IMAGE: images/ch4_test_setup.pdf — Hình 4.4. Sơ đồ bố trí thử nghiệm, dụng cụ đo và các điểm đo của Hệ thống A]

### 4.2.3. Điều kiện an toàn khi thử nghiệm

* **Mọi thử nghiệm có động cơ chỉ được thực hiện khi bánh xe không chạm đất (wheel off the ground).** Xe hoặc bánh xe được đặt trên giá, bánh xe quay tự do, được cố định chắc chắn, không có vật gì gần nan hoa; không dùng tay hãm bánh xe đang quay.
* Nguồn bench supply được đặt điện áp 48 V và **giới hạn dòng (tối đa 2 A) trước khi nối** vào module; dòng tiêu thụ được theo dõi liên tục trên màn hình của nguồn.
* Trình tự cấp nguồn: board STM32 trước (PWM ở mức thấp), module sau; khi tắt thì ngược lại. Mọi thay đổi dây nối chỉ thực hiện khi đã ngắt cả hai nguồn.
* Có hai cách dừng khẩn cấp độc lập: bóp phanh (cắt PWM bằng firmware) và tắt ngõ ra của bench supply (cắt công suất).
* Kẹp đất của oscilloscope chỉ nối vào đất tín hiệu chung (P11-10 / chân 6 của module), không nối vào dây pha động cơ. [TODO: ghi rõ oscilloscope cấp nguồn qua dây có tiếp đất hay chạy pin, và bench supply có ngõ ra cách ly với đất hay không]
* Không thử nghiệm trên đường và không có người ngồi trên xe trong toàn bộ quá trình thử.

[INSERT IMAGE: ảnh thực tế A-02 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.5. Bánh xe được nâng khỏi mặt đất và cố định trên giá thử]

### 4.2.4. Quy trình kiểm thử

Quy trình gồm sáu giai đoạn, kế thừa từ tài liệu `docs/BRINGUP.md` của dự án:

1. **Giai đoạn 0 – phần mềm:** build Release không cảnh báo; chạy kiểm thử host.
2. **Giai đoạn 1 – board STM32 đứng riêng:** nạp firmware; kiểm tra nhật ký khởi động trên RS232, lệnh `status`, `tasks`; LCD ở trạng thái ARMING/READY; PC6 phẳng 0 V khi VR1 ở mức nhỏ nhất; kiểm tra arming, phanh (nối PD2 xuống GND), đặt tốc độ tối đa và lưu EEPROM.
3. **Giai đoạn 2 – ESP8266:** truy cập trang web, kiểm tra telemetry, nhật ký, đặt tốc độ tối đa, console web.
4. **Giai đoạn 3 – mạch giao tiếp (chưa nối module):** đo tầng PWM out (TP1, TP2), bộ chia FG, bộ chia tay ga.
5. **Giai đoạn 4 – cấp nguồn module, chưa nối động cơ:** LED module nháy 1 Hz, FG ở mức thấp, LCD READY; (tùy chọn) quan sát module báo lỗi khi có lệnh ga mà không có động cơ.
6. **Giai đoạn 5 – nối động cơ, bánh xe không chạm đất, nguồn giới hạn dòng:** khi PWM = 0, quay bánh xe bằng tay để kiểm tra tín hiệu Hall (TC-21); tăng ga từ từ; kiểm tra chiều quay; hiệu chuẩn bánh xe (`fg`) và bảng tốc độ; kiểm tra giới hạn tốc độ, phanh khi đang quay, lỗi dây ga.

### 4.2.5. Bảng kết quả kiểm thử

Kết quả của các ca kiểm thử phần mềm (TC-01 đến TC-03) được ghi theo lần chạy ngày 07/12/2026. Kết quả các ca kiểm thử phần cứng và chức năng cần được tác giả điền từ số liệu đo thực tế.

**Bảng 4.4.** Kết quả kiểm thử Hệ thống A

| Mã | Hạng mục | Cách thực hiện / điểm đo | Tiêu chí đạt | Kết quả |
|---|---|---|---|---|
| TC-01 | Build firmware | `cmake --build`, preset Release | 0 lỗi, 0 cảnh báo | **Đạt** |
| TC-02 | Kiểm thử đơn vị trên máy tính | `make -C tests/host` (50 phép kiểm tra) | `ALL TESTS PASSED` | **Đạt** |
| TC-03 | Tương thích giao thức STM32 – ESP8266 | `cross_test` | `CROSS TESTS PASSED` | **Đạt** |
| TC-04 | Nguồn +5 V cho testboard | VOM tại TP5 | 4,75–5,25 V | [TODO: giá trị đo] |
| TC-05 | PWM tại STM32 | Oscilloscope tại TP1, VR1 ở 3 vị trí | 5 kHz ± 1 %; 0/3,3 V; hệ số chu kỳ khớp giá trị PWM trên LCD | [TODO: f, biên độ, D] |
| TC-06 | PWM tại module | Oscilloscope tại TP2, cùng 3 vị trí VR1 | 0/≈ 5 V; không đảo; sai khác hệ số chu kỳ so với TP1 ≤ 1 % | [TODO: biên độ, D] |
| TC-07 | Fail-safe đầu ra | TP2 khi nhấn RESET, khi đang nạp firmware, khi board STM32 mất nguồn | TP2 ở mức thấp (≈ 0 V) | [TODO] |
| TC-08 | Tín hiệu FG | Oscilloscope tại TP3 và TP4 khi bánh xe quay ổn định | Biên độ 5 V / ≈ 3,4 V; $f_{FG} \approx v\,p/(3{,}6\,C)$, ví dụ ≈ 90 Hz ở 15 km/h | [TODO: f đo được và tốc độ trên LCD] |
| TC-09 | Tay ga ngoài | VOM tại TP6 khi nhả và khi hết ga; giá trị THR trên LCD | $V_{PC3} \approx 0{,}6\,V_{thr}$; THR 0 % khi nhả, 100 % khi hết ga | [TODO: điện áp đo] |
| TC-10 | Lỗi dây ga | Chọn nguồn EXT, rút dây tín hiệu tay ga | LCD báo lỗi THR, PWM = 0; cắm lại và nhả ga → ARMING → READY | [TODO] |
| TC-11 | Arming khi khởi động | Cấp nguồn khi VR1 khác 0 | Trạng thái ARMING, PWM = 0; đưa VR1 về 0 ≥ 200 ms → READY | [TODO] |
| TC-12 | Phanh khi đang quay | Bóp phanh / nối PD2 xuống GND khi bánh xe đang quay; quan sát TP2 | PWM tắt ngay; LCD BRAKE; nhả phanh khi ga khác 0 thì không chạy lại | [TODO] |
| TC-13 | Trạng thái chờ của module | Quan sát LED module, TP3, LCD | LED nháy 1 Hz, FG mức thấp, LCD READY | [TODO] |
| TC-14 | Hiệu chuẩn tốc độ | Quy trình mục 3.2.4 | Bảng 4 điểm tăng dần, hợp lệ | **Đã thực hiện** (Bảng 4.6) |
| TC-15 | Giới hạn tốc độ | Đặt 10, 15, 20 km/h; vặn hết ga; đọc tốc độ xác lập trên LCD | Tốc độ xác lập ≤ giới hạn + 0,5 km/h | [TODO: tốc độ đo ở từng mức] |
| TC-16 | Đặt tốc độ tối đa trên LCD | Đổi giá trị bằng thanh trượt / nút; tắt và bật lại nguồn | Hiển thị "Saved"; giá trị được giữ sau khi bật lại | [TODO] |
| TC-17 | Đặt tốc độ tối đa trên web | Gửi giá trị trong và ngoài dải 10–26 | Trong dải: HTTP 202, sự kiện `cmd` thành công, LCD cập nhật, lưu EEPROM; ngoài dải: HTTP 400 | [TODO] |
| TC-18 | Telemetry và console web | Quan sát trang web khi bánh xe quay; gửi `status` từ web | Số liệu cập nhật liên tục (≈ 10 lần/s); console trả kết quả | [TODO] |
| TC-19 | Dòng tiêu thụ không tải | Đọc dòng trên bench supply ở các mức hệ số chu kỳ của Bảng 4.6 | Nhỏ hơn giới hạn 2 A | [TODO: bảng dòng theo hệ số chu kỳ] |
| TC-20 | (Tùy chọn) Mã lỗi module | Giai đoạn 4: vặn ga khi chưa nối động cơ | LCD hiển thị lỗi MOD với mã đúng, PWM bị cắt | [TODO / không thực hiện] |
| TC-21 | Tín hiệu cảm biến Hall | Module đã cấp nguồn, PWM = 0; quay bánh xe bằng tay; đo TP8 (H1, H2, H3) bằng oscilloscope khi quay và bằng VOM ở các vị trí dừng | Mỗi dây chuyển giữa ≈ 0 V và ≈ 5 V; đủ 6 mã hợp lệ theo thứ tự, không có 000/111; mỗi dây có 26 chu kỳ trong một vòng bánh xe | [TODO] |

## 4.3. Kết quả và thảo luận

### 4.3.1. Kết quả kiểm thử tự động

Bộ kiểm thử trên máy tính (50 phép kiểm tra) và bộ kiểm thử tương thích giao thức đều đạt. Các kết quả có ý nghĩa định lượng được in ra trong quá trình chạy:

**Bảng 4.5.** Một số kết quả của kiểm thử tự động

| Nội dung kiểm thử | Kết quả |
|---|---|
| Giới hạn 15 km/h → hệ số chu kỳ trần | cap = 688 ‰, hệ số chu kỳ 719 ‰ (71,9 %), đúng với tính toán ở mục 2.5.3 |
| Lệnh `MAXSPD` trong dải / ngoài dải | `ACK_OK` / `ACK_ERR_RANGE` |
| FG mô phỏng ứng với 25 km/h | Tốc độ tính được 25,0 km/h, 347 vòng/phút |
| Mã lỗi FG số 4 (4 × 200 ms thấp, sau đó 2 s cao) | Giải mã đúng "locked rotor", tốc độ bị đánh dấu không hợp lệ; mã được xóa sau khi hết lỗi |
| Bánh xe quay rất chậm (pha thấp gần 200 ms) | Không giải mã nhầm thành mã lỗi; tốc độ 0,4 km/h |
| Nhiễu FG (300 cạnh trong một chu kỳ điều khiển) | Ngắt FG bị che tạm thời, cảnh báo được ghi nhật ký, sau đó được bật lại |
| Khung `$TEL`/`$INF`/`$LOG`/`$ACK` do STM32 tạo | ESP8266 phân tích đúng, CRC hợp lệ; khung `$CMD` do ESP8266 tạo được STM32 phân tích đúng |

Các kiểm thử này xác nhận tính đúng của phần logic, nhưng tín hiệu FG được mô phỏng nên không thay thế được kiểm thử trên phần cứng.

### 4.3.2. Đặc tính tốc độ theo hệ số chu kỳ

Bảng 4.6 là kết quả hiệu chuẩn đo trên bàn thử (bánh xe không chạm đất, tốc độ xác lập đọc trên LCD), cũng chính là bảng `CFG_SPEED_CAL_TABLE` được firmware sử dụng. [TODO: điện áp nguồn khi đo; mỗi điểm đo mấy lần]

**Bảng 4.6.** Kết quả hiệu chuẩn tốc độ – hệ số chu kỳ (bánh xe không tải)

| Hệ số chu kỳ tại chân 8 | Tốc độ xác lập | Tần số FG tương ứng (tính) | Dòng nguồn |
|---|---|---|---|
| 44,5 % | 5,5 km/h | ≈ 33 Hz | [TODO] |
| 62,0 % | 11,4 km/h | ≈ 69 Hz | [TODO] |
| 79,0 % | 17,6 km/h | ≈ 106 Hz | [TODO] |
| 100 % | 25,6 km/h | ≈ 154 Hz | [TODO] |

[INSERT IMAGE: images/ch4_speed_calibration.pdf — Hình 4.6. Tốc độ bánh xe theo hệ số chu kỳ PWM (điểm đo) và đường nội suy tuyến tính dùng trong firmware]

Nhận xét:

* Bốn điểm đo nằm gần trên một đường thẳng: hồi quy tuyến tính cho độ dốc khoảng 0,36 km/h cho mỗi 1 % hệ số chu kỳ với hệ số xác định $R^2 \approx 0{,}999$. Độ dốc từng đoạn tăng nhẹ từ 0,34 lên 0,38 km/h/%. Điều này phù hợp với mô hình ở mục 1.1.2: khi không tải, tốc độ gần tỉ lệ với điện áp trung bình đặt lên động cơ.
* Đường thẳng cắt trục hoành ở khoảng **28–30 %** hệ số chu kỳ (28,2 % theo đoạn đầu của bảng, 30 % theo đường hồi quy), khớp với quan sát trong quá trình phát triển rằng bánh xe chỉ bắt đầu quay khi hệ số chu kỳ khoảng 30 %. Như vậy dải 10–28 % – trong đó module đã nhận lệnh chạy – không tạo ra chuyển động. Với số liệu hiện có không tách được nguyên nhân là do cách module ánh xạ lệnh VSP/PWM thành điện áp ra, do ma sát và mômen răng của động cơ, hay do thuật toán khởi động của module; để làm rõ cần đo thêm điện áp pha hoặc dòng điện ở vùng này.
* Phiên bản firmware trước dùng mô hình đơn giản: tốc độ tỉ lệ với $(D - 10\,\%)$ và đạt giá trị lớn nhất ở $D = 100\,\%$ (đo được 25,7 km/h, làm tròn lên 26 km/h; commit `25ccfd0`). Với đặc tính thực tế có điểm bắt đầu quay khoảng 28–30 %, mô hình này cho trần hệ số chu kỳ quá thấp (đặt giới hạn 10 km/h nhưng bánh xe chỉ đạt khoảng 5,5 km/h). Lỗi được phát hiện khi chạy thử và được khắc phục bằng bảng hiệu chuẩn đo thực tế (commit `d3352c8`, ngày 06/12/2026). Hai lần đo tốc độ ở 100 % hệ số chu kỳ trong hai lần hiệu chuẩn cho 25,7 km/h và 25,6 km/h, cho thấy độ lặp lại tốt trong cùng điều kiện nguồn.
* Ở 100 % hệ số chu kỳ tốc độ không tải chỉ đạt 25,6 km/h, nên mức đặt 26 km/h tương ứng với không giới hạn (cap = 100 %) trong điều kiện thử.

Với $p = 26$ và $C = 1{,}2$ m, tần số FG nằm trong khoảng 30–154 Hz ở dải tốc độ thử (chu kỳ 6,5–33 ms). Bộ đếm TIM5 có độ phân giải 1 µs nên sai số lượng tử của phép đo chu kỳ nhỏ hơn 0,02 %, không đáng kể so với độ phân giải hiển thị 0,1 km/h. Tốc độ nhỏ nhất đo được bị giới hạn bởi thời gian chờ FG 1,5 s:

$$
v_{min} = \frac{3{,}6\, C}{p\, T_{timeout}} = \frac{3{,}6 \cdot 1{,}2}{26 \cdot 1{,}5} \approx 0{,}11\ \text{km/h}
$$

Lưu ý rằng tốc độ được đọc từ chính phép đo FG của hệ thống, không phải từ một thiết bị đo độc lập; độ chính xác tuyệt đối phụ thuộc vào chu vi bánh xe ước lượng (mục 3.2.5). [TODO: nếu có, so sánh với tốc độ đo bằng máy đo tốc độ vòng quay cầm tay hoặc đồng hồ tốc độ xe đạp]

### 4.3.3. Ánh xạ tay ga và giới hạn tốc độ

Kết hợp ánh xạ tay ga (Hình 2.10) với điểm bắt đầu quay khoảng 28 % hệ số chu kỳ, có thể tính được vị trí tay ga tại đó bánh xe bắt đầu quay với từng mức giới hạn (Bảng 4.7).

**Bảng 4.7.** Vị trí tay ga ứng với lúc bánh xe bắt đầu quay (tính từ bảng hiệu chuẩn và phép tính của firmware)

| Tốc độ tối đa đặt | Hệ số chu kỳ khi hết ga | Vị trí tay ga khi hệ số chu kỳ đạt 28,2 % |
|---|---|---|
| 10 km/h | 57,7 % | ≈ 40 % hành trình |
| 15 km/h (mặc định) | 71,9 % | ≈ 32 % hành trình |
| 20 km/h | 85,3 % | ≈ 27 % hành trình |
| 26 km/h | 100 % | ≈ 23 % hành trình |

Như vậy với cách ánh xạ hiện tại (chế độ SCALE, hệ số chu kỳ bắt đầu từ 10 %), một phần đáng kể đầu hành trình tay ga không làm bánh xe quay, và phần này càng lớn khi giới hạn tốc độ càng thấp. Đây không phải lỗi an toàn nhưng làm giảm độ "nhạy" của tay ga; hướng cải tiến được nêu ở mục 5.3. [TODO: xác nhận bằng quan sát thực tế – vị trí tay ga/VR1 khi bánh xe bắt đầu quay]

Đối với giới hạn tốc độ, cơ chế hai lớp (bảng hiệu chuẩn cho trần hệ số chu kỳ và governor dựa trên tốc độ FG) có ưu điểm là trần hệ số chu kỳ hoạt động ngay cả khi chưa có phản hồi tốc độ, còn governor chỉ can thiệp khi tốc độ thực vượt giới hạn (ví dụ khi điện áp nguồn cao hơn lúc hiệu chuẩn). Tuy nhiên vì module chạy vòng hở, khi có tải (người lái, dốc) tốc độ thực ở cùng hệ số chu kỳ sẽ thấp hơn giá trị hiệu chuẩn không tải; khi đó hệ thống không tự tăng hệ số chu kỳ để bù, tức là giới hạn tốc độ chỉ đóng vai trò **giới hạn trên**, không phải điều khiển tốc độ. [TODO: kết quả TC-15 – tốc độ xác lập đo được ở các mức giới hạn 10/15/20 km/h]

### 4.3.4. Các chức năng an toàn, giao diện và truyền thông

[TODO: tóm tắt kết quả TC-07, TC-10 đến TC-13, TC-16 đến TC-18 và TC-21 kèm ảnh A-08 đến A-18 và A-22]

Dựa trên lịch sử phát triển, các chức năng sau đã được sử dụng thực tế trên bàn thử: đặt tốc độ tối đa trên LCD và trên web, lưu cấu hình vào EEPROM (lỗi không lưu khi đặt từ web đã được sửa ở commit `0ded1b2`), hiệu chuẩn bánh xe bằng lệnh `fg` (commit `2b3f041`). Các ảnh dạng sóng cần chèn ở mục này:

[INSERT IMAGE: ảnh thực tế A-08 và A-09 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.7. Dạng sóng PWM: (a) tại PC6 (TP1); (b) tại chân 8 của SNR8503M (TP2), cùng vị trí tay ga]

[INSERT IMAGE: ảnh thực tế A-10 và A-11 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.8. Tín hiệu FG khi bánh xe quay ổn định: (a) tại chân 9 của module (TP3); (b) tại PC7 sau bộ chia áp (TP4)]

[INSERT IMAGE: ảnh thực tế A-12 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.9. Ngõ ra tầng PWM (TP2) khi nhấn RESET board STM32: giữ mức thấp]

[INSERT IMAGE: ảnh thực tế A-16 và A-17 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.10. LCD thực tế: (a) trạng thái BRAKE khi bóp phanh; (b) màn hình đặt tốc độ tối đa sau khi lưu]

[INSERT IMAGE: ảnh thực tế A-18 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.11. Trang web trên điện thoại: telemetry và đặt tốc độ tối đa]

[INSERT IMAGE: ảnh thực tế A-22 (xem HUONG_DAN_CHUP_ANH.md) — Hình 4.12. Tín hiệu Hall H1 tại cổng Hall của module SNR8503M (TP8) khi quay bánh xe bằng tay]

### 4.3.5. Đánh giá mức độ đáp ứng yêu cầu

**Bảng 4.8.** Đánh giá theo yêu cầu chức năng và phi chức năng của Hệ thống A

| Yêu cầu | Hiện thực trong firmware | Bằng chứng hiện có | Đánh giá |
|---|---|---|---|
| FR-A1, FR-A2 (nguồn ga, vùng chết) | Có | Mã nguồn; TC-09 | [TODO sau TC-09] |
| FR-A3 (arming) | Có | TC-11 | [TODO] |
| FR-A4 (phanh) | Có, cắt trong ngắt EXTI2 | TC-12 | [TODO] |
| FR-A5 (PWM 5 kHz, 0/5 V) | Có | TC-05, TC-06 | [TODO] |
| FR-A6 (giới hạn tốc độ) | Có (bảng hiệu chuẩn + governor) | TC-02 (logic), TC-14 (hiệu chuẩn), TC-15 | Logic đạt; [TODO: kết quả đo TC-15] |
| FR-A7 (đo tốc độ, mã lỗi FG) | Có | TC-02 (mô phỏng), TC-08 | Logic đạt; [TODO: TC-08] |
| FR-A8 (phát hiện lỗi) | Có (THR, MOD, ADC; UV/OV/OC chưa bật) | TC-02, TC-10, TC-20 | Đạt một phần (chưa đo điện áp pin, dòng điện) |
| FR-A9, FR-A10 (LCD, EEPROM) | Có | TC-16; lịch sử commit | [TODO] |
| FR-A11 (web) | Có | TC-03, TC-17, TC-18 | Giao thức đạt; [TODO: TC-17, TC-18] |
| FR-A12 (console, nhật ký) | Có | TC-02, sử dụng trong quá trình hiệu chuẩn | [TODO] |
| NFR-A1 (fail-safe) | Có (mạch + firmware) | Phân tích mạch (Bảng 2.8), TC-07 | [TODO] |
| NFR-A2, NFR-A3 (thời gian thực, giám sát) | Có | Thiết kế; lệnh `tasks` | [TODO] |
| NFR-A4 (CRC, A/B) | Có | TC-02, TC-03 | Đạt (mức logic) |
| NFR-A6 (kiểm thử được) | Có | TC-01 đến TC-03 | Đạt |
| NFR-A8 (an toàn thử nghiệm) | Quy trình | Mục 4.2.3, ảnh A-01, A-02 | Đạt (theo quy trình áp dụng) |

### 4.3.6. Thảo luận về Hệ thống B

Hệ thống B chưa có kết quả vận hành. Từ kinh nghiệm của Hệ thống A, có thể rút ra một số điểm sẽ áp dụng khi tiếp tục gỡ lỗi: (1) cần xác định bảng chuyển mạch Hall – pha bằng thực nghiệm ở điện áp thấp; Hệ thống A cung cấp sẵn động cơ và bộ dây Hall đã biết là hoạt động tốt, nên có thể dùng để so sánh mã Hall và chiều quay; (2) cần đi theo từng giai đoạn với giới hạn dòng thấp để tránh hư hỏng MOSFET khi logic $\overline{SD}$/IN chưa đúng; (3) với oscilloscope một kênh, việc kiểm tra thời gian chết và thứ tự HO/LO phải đo lần lượt từng tín hiệu với cùng nguồn kích (trigger) là tín hiệu IN; (4) có thể kiểm tra trước bộ dây Hall của động cơ trên Hệ thống A (TC-21): nếu bộ dây đạt, mã Hall sai đọc được trên Hệ thống B chỉ còn có thể do mạch giao tiếp hoặc firmware của Hệ thống B.

### 4.3.7. Hạn chế của phương pháp thử nghiệm

* Toàn bộ thử nghiệm được thực hiện khi bánh xe không tải; chưa đánh giá được đáp ứng khi có người lái, khi lên dốc hoặc khi tăng tốc mạnh.
* Nguồn bench supply giới hạn 2 A nên không thử được các chế độ dòng lớn và các bảo vệ quá dòng của module.
* Oscilloscope một kênh không cho phép đo trực tiếp quan hệ thời gian giữa hai tín hiệu.
* Tốc độ được đo bằng chính hệ thống (FG), chưa có thiết bị đo độc lập.
* Bảng hiệu chuẩn phụ thuộc điện áp nguồn lúc đo; khi dùng pin thật (điện áp thay đổi theo mức sạc) quan hệ hệ số chu kỳ – tốc độ sẽ thay đổi.

# CHƯƠNG 5. KẾT LUẬN

## 5.1. Tổng kết kết quả đạt được

Đồ án đã xây dựng một nguyên mẫu để khảo sát nguyên lý của bộ điều khiển xe đạp điện dùng động cơ BLDC, theo hướng đi từ đơn giản đến phức tạp với hai hệ thống. Các kết quả chính:

1. **Cơ sở lý thuyết:** đã hệ thống hóa nguyên lý động cơ BLDC, cảm biến Hall (nguyên lý, cách bố trí, mã Hall và mạch giao tiếp) và điều khiển sáu bước theo cảm biến Hall, nguyên lý PWM, MOSFET, driver nửa cầu và mạch bootstrap, tín hiệu FG và tay ga, cùng các đặc điểm của STM32F407 và module SNR8503M.
2. **Hệ thống A hoạt động trên bàn thử:** board STM32F407ZGT6 với firmware của đồ án điều khiển module SNR8503M (chuyển mạch sáu bước theo cảm biến Hall của động cơ) qua testboard P11; bánh xe quay theo tay ga, tốc độ tối đa đặt được trong khoảng 10–26 km/h từ LCD hoặc trang web và được lưu vào EEPROM.
3. **Lớp điều khiển có các cơ chế an toàn:** kích hoạt đầu ra chỉ sau khi nhả ga, cắt PWM trong ngắt khi phanh, phát hiện lỗi dây ga và lỗi của module (giải mã mã lỗi trên chân FG), giám sát tác vụ và watchdog; mạch PWM out hai transistor được thiết kế để mặc định ở mức thấp khi vi điều khiển chưa điều khiển chân.
4. **Đặc tính tốc độ – hệ số chu kỳ của hệ module + động cơ** được đo và đưa vào firmware dưới dạng bảng hiệu chuẩn: quan hệ gần tuyến tính ($R^2 \approx 0{,}999$), bánh xe bắt đầu quay ở khoảng 28–30 % hệ số chu kỳ và đạt 25,6 km/h ở 100 % khi không tải. Việc phát hiện và sửa mô hình tuyến tính ban đầu (cho giới hạn quá thấp) là một kết quả khảo sát có ý nghĩa thực tế.
5. **Phần mềm có thể kiểm thử:** bản build Release không cảnh báo; 50 phép kiểm tra tự động và kiểm thử tương thích giao thức giữa STM32 và ESP8266 đều đạt.
6. **Hệ thống B:** đã thiết kế và hàn hoàn chỉnh testboard ba nửa cầu IR2104 – IRFB4115 với nguồn logic, đo dòng và điều hòa tín hiệu vào (gồm ngõ vào cho cảm biến Hall loại cực thu hở hoặc đẩy – kéo); đã xây dựng kế hoạch đưa vào hoạt động theo giai đoạn và phác thảo firmware chuyển mạch theo Hall.

## 5.2. Những mặt còn hạn chế

* **Hệ thống B chưa hoạt động:** khi cấp điện bánh xe chưa quay; chưa có firmware hoàn chỉnh trong kho mã và chưa xác định được nguyên nhân.
* **Hệ thống A phụ thuộc module thương mại:** thuật toán chuyển mạch, điều chế công suất và bảo vệ quá dòng nằm trong module SNR8503M, đồ án chưa can thiệp được vào các phần này; module chạy vòng hở nên tốc độ phụ thuộc điện áp nguồn và tải.
* **Hệ thống A chưa giám sát trực tiếp cảm biến Hall:** việc đọc Hall do module đảm nhận; chức năng trích tín hiệu Hall về STM32 đã có trong firmware nhưng đang tắt và chưa lắp mạch, nên lỗi cảm biến Hall (ví dụ đứt dây) không được STM32 phát hiện trực tiếp mà chỉ biểu hiện gián tiếp qua hoạt động của động cơ hoặc lỗi của module.
* **Giới hạn tốc độ dựa trên hiệu chuẩn không tải:** bảng hiệu chuẩn đo ở một mức điện áp nguồn và không tải; governor chỉ giảm đầu ra khi vượt tốc độ chứ không điều chỉnh tốc độ theo giá trị đặt.
* **Hành trình ga "chết":** với cách ánh xạ hiện tại, khoảng 23–40 % đầu hành trình tay ga (tùy giới hạn tốc độ) không làm bánh xe quay.
* **Chưa đo điện áp pin và dòng điện:** các mạch và chức năng tương ứng đã được thiết kế nhưng đang tắt, nên chưa có bảo vệ thấp áp/quá áp/quá dòng ở phía STM32.
* **Phạm vi thử nghiệm hẹp:** chỉ thử khi bánh xe không chạm đất, với nguồn 48 V / 2 A, oscilloscope một kênh; chưa thử khi có tải, chưa thử với pin thật, chưa thử trên đường.
* **Tài liệu dự án chưa đồng bộ:** một số file trong `docs/` còn ghi tham số cũ (dải 10–35 km/h, 23 cặp cực, chu vi 1590 mm).
* **Dải đặt tốc độ:** giới hạn trên 26 km/h lớn hơn mức 25 km/h thường được dùng để định nghĩa xe đạp điện trong các quy chuẩn (ví dụ QCVN 68:2013/BGTVT, EN 15194) [14] [TODO: kiểm tra lại trích dẫn quy chuẩn áp dụng].

## 5.3. Hướng phát triển

Các hướng phát triển dưới đây chỉ áp dụng cho hệ thống khảo sát hiện tại.

**Đối với Hệ thống A:**

1. **Bỏ hành trình ga chết:** ánh xạ đầu ra sang hệ số chu kỳ bắt đầu từ điểm bắt đầu quay (khoảng 28–30 %) thay vì 10 %, tức $D_{PWM} = D_{start} + out\,(D_{cap} - D_{start})/1000$, trong đó $D_{start}$ lấy từ bảng hiệu chuẩn.
2. **Điều khiển tốc độ vòng kín trên STM32:** dùng tốc độ đo từ FG làm phản hồi cho một bộ điều khiển PI, thay cho cặp "bảng hiệu chuẩn + governor", để giữ đúng tốc độ đặt khi tải và điện áp thay đổi.
3. **Bật đo điện áp pin** (bộ chia 100 kΩ / 5,6 kΩ đã thiết kế) để bảo vệ thấp áp/quá áp và bù ảnh hưởng của điện áp tới bảng hiệu chuẩn (ví dụ chuẩn hóa hệ số chu kỳ theo $V_{DC}$). Trước khi bật cần đổi các ngưỡng trong `config.h` theo nguồn thực tế: giá trị mặc định ứng với pin 36 V (10S; thấp áp 31 V, quá áp 44 V), nên với nguồn 48 V đang dùng, lỗi quá áp sẽ được báo sau 0,5 s và đầu ra bị cắt.
4. **Bật đo dòng** (cảm biến dòng ở chân PA4) để giới hạn dòng khởi động và phát hiện quá tải.
5. **Bật chức năng trích tín hiệu Hall:** lắp ba bộ chia 47 kΩ / 100 kΩ từ các dây H1–H3 tới P11-2, P11-4, P11-7 và bật `CFG_HALL_TAP_ENABLE`. Firmware đã có sẵn phần đọc mã Hall, cảnh báo mã 000/111 và tính tốc độ từ Hall; khi đó STM32 phát hiện được lỗi cảm biến Hall độc lập với module và có thể so sánh tốc độ tính từ Hall với tốc độ tính từ FG.
6. **Giới hạn trên của tốc độ đặt** ở 25 km/h cho phù hợp quy chuẩn, nếu được xác nhận.
7. **Mở rộng thử nghiệm:** thử có tải trên con lăn hoặc giá thử có phanh tải, thử với pin thật, đo tốc độ bằng thiết bị độc lập; chỉ sau đó mới xem xét thử trên đường với đầy đủ biện pháp an toàn.
8. **Cải thiện độ tin cậy của tín hiệu phanh:** công tắc thường hở không phát hiện được đứt dây; có thể dùng công tắc thường đóng hoặc cảm biến có kiểm tra dây.
9. Cập nhật tài liệu `docs/` cho thống nhất với mã nguồn; đóng hộp mạch và chuẩn hóa đầu nối.

**Đối với Hệ thống B:**

1. Hoàn thành việc đưa testboard vào hoạt động theo kế hoạch ở mục 3.5.3, bắt đầu từ kiểm tra nguồn logic, ngõ vào Hall và logic driver trước khi cấp nguồn công suất.
2. Viết firmware chuyển mạch sáu bước theo Hall cho STM32F103 (TIM1 với sự kiện COM, TIM4 cho Hall), bảo vệ quá dòng dựa trên tín hiệu I_sense, sau đó chuyển lớp điều khiển của Hệ thống A sang.
3. So sánh Hệ thống B với Hệ thống A trên cùng động cơ và cùng nguồn: đặc tính tốc độ – hệ số chu kỳ, dòng không tải, nhiệt độ MOSFET.
4. **Dùng tín hiệu Hall làm phản hồi tốc độ và phát hiện kẹt rotor:** mã Hall đổi 6 lần trong mỗi chu kỳ điện (156 lần mỗi vòng bánh xe), trong khi tín hiệu FG mà Hệ thống A sử dụng chỉ có một xung mỗi chu kỳ điện, nên tốc độ được cập nhật thường xuyên hơn. Tín hiệu này có thể làm phản hồi cho bộ điều khiển tốc độ vòng kín; ngoài ra, nếu không có lần đổi mã nào trong khi đang cấp dòng thì đó là dấu hiệu kẹt rotor.

---

# TÀI LIỆU THAM KHẢO

[1] Snaner Technology Co., Ltd., *SNR8503M_6-80V_20A HALL BLDC MODULE – User Manual*, V1.0 (file `SNR8503M_6-80V_20A_HALL_BLDC_MODULE_UserManual_V1.0.pdf`).

[2] *STM32F407ZGT6 Development Board – Schematic* (file `STM32F407ZGT6 Development Board.pdf`).

[3] STMicroelectronics, *RM0090 Reference manual: STM32F405/415, STM32F407/417, STM32F427/437 and STM32F429/439 advanced Arm-based 32-bit MCUs*; *STM32F405xx/STM32F407xx Datasheet (DS8626)*.

[4] STMicroelectronics, *STM32F103x8/STM32F103xB Datasheet (DS5319)*.

[5] Infineon Technologies (International Rectifier), *IR2104(S) Half-Bridge Driver – Datasheet*; International Rectifier, *AN-978: HV Floating MOS-Gate Driver ICs*.

[6] Infineon Technologies (International Rectifier), *IRFB4115PbF HEXFET Power MOSFET – Datasheet*.

[7] Microchip Technology, *MCP601/1R/2/3/4 – 2.7V to 6.0V Single Supply CMOS Op Amps – Datasheet*; *AT24C512C – I²C-Compatible Serial EEPROM – Datasheet*.

[8] P. Yedamale, *Brushless DC (BLDC) Motor Fundamentals*, Microchip Technology, Application Note AN885, 2003.

[9] R. Krishnan, *Permanent Magnet Synchronous and Brushless DC Motor Drives*, CRC Press, 2010.

[10] N. Mohan, T. M. Undeland, W. P. Robbins, *Power Electronics: Converters, Applications, and Design*, 3rd ed., Wiley, 2003.

[11] FreeRTOS, *The FreeRTOS Reference Manual* và tài liệu trực tuyến tại freertos.org.

[12] LVGL, *LVGL v9 Documentation*, docs.lvgl.io.

[13] Espressif Systems, *ESP8266EX Datasheet*.

[14] [TODO: quy chuẩn áp dụng về xe đạp điện, ví dụ QCVN 68:2013/BGTVT – Quy chuẩn kỹ thuật quốc gia về xe đạp điện; EN 15194 – Cycles: Electrically power assisted cycles (EPAC)]
