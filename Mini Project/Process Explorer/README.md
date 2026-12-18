# Process Explorer

1 tool nhỏ thực hiện những gì tool Process Explorer của Windows đã làm ! Bên trong nó sẽ dùng bộ api CreateToolhelp32Snapshot, để chụp lại toàn bộ tiến trình đang hoạt động ngay tại thời điểm đó.Sau đó thực hiện sắp xếp cây gia phả =)) cha con lại và dùng đệ qui để in ra các cụm tiến trình !  

<p align="center">
&#x20; <img src="./1.png" alt="1.png">
</p>

Tool có 3 chế độ : 
1. Chạy trực tiếp để in ra full những tiến trình đã chụp được ! 
2. Tìm kiếm và in cụm tiến trình ( nếu có cha con ) bằng input đầu vào là số pid ! 
3. Tìm kiếm và in cụm tiến trình ( nếu có cha con ) bằng input đầu vào là tên ứng dụng.exe !

 <p align="center">
&#x20; <img src="./2.png" alt="2.png">
</p>

Điểm yếu chưa update : 
- Chưa có cơ chế để update liên tục ( có thể là vài giây snapshot 1 lần ? ) => Những gì in ra sau khi chạy tool nếu đem đi so với những gì hiển thị tại tool gốc là Process Explorer của Windows. 100% Sẽ bị thiếu những tiến trình mới / tiến trình cũ được thực hiện ngay sau khoảng khắc chụp snapshot!
- Ở chế độ tìm kiếm với input, hoàn toàn chưa có chức năng in tiến trình cha nếu như input là tiến trình con !!! 

 <p align="center">
&#x20; <img src="./3.png" alt="3.png">
</p>

Như đã nói , nếu input là tiến trình con thì sẽ mất mối liên hệ cha nếu k thêm logic tìm và in thêm tiến trình cha !  
 
