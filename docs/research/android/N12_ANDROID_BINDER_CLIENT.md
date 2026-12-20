# Binder client candidate

Explicit CanService binding with DATA_CTRL_SERVICE, descriptor and transaction codes 2/3/4 from pinned evidence. Callback validates caller package and complete BK report, posts to main thread with generation guard. Client close unregisters and unbinds. RX hook CI passed 50668403819 and 50668403798. No UI activation yet; synchronous Binder calls, callback queue bounds and signature authorization need further review. Device compatibility unverified.
