<!-- after: ## 你真的需要 get/set 吗？ -->

设计余票数，先封装成私有成员，再送上一个 `setRemaining(int)`。很好，现在不能写 `remaining = -1` 了。请用户改写成 `setRemaining(-1)`，咱们继续卖票。

调用者真正想做的是「订 3 张」。于是实验的 `SeatPool` 只给 `reserve(3)`，方法自己核对请求。余额从 4 减到 1。再订 2 张就返回 `false`，原来的 1 仍归池子管。查余额的界面有 `remaining() const`，可以读数字而不必懂修改规则。构造函数还会拒绝负容量，要不然第一笔交易还没做，状态已经坏了。

试在 `main` 写 `balcony.remaining() = -1;`。返回的是一个 `int` 值，调用方连这个借口都没有。要真写错业务，去改 `reserve` 里那一处检查。

<!-- lab: 07_class -->

另一个例子的预约请求用 `struct Booking` 收数据。`45min` 是 `std::chrono_literals` 提供的时长字面量，类型是 `std::chrono::minutes`。C++20 的 `.passengers = 2` 给 `passengers` 成员设初值，免得读者拿一个裸数字猜它指的是座位还是人数。`print_booking` 自己先检查时长、人数范围和舱位，确认过才打印。填 `.passengers = 0`，第二条就打印 `rejected`。哪怕类型都写对了，业务上还是可以填得离谱。

<!-- lab: 15_api -->

[Core Guidelines C.131 的 getter 和 setter 示例](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rh-get)
