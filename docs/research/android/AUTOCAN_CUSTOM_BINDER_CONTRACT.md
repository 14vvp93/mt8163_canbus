# AutoCan custom Binder contract

Source: 14vvp93/public_worker revision 8794b5ec1453aa452e69715e7d7fa41903d7782c, artifacts/AutoCan/jadx/sources/com/hcn/autocan/aidl/{ICustomDataServices,ICustomDataCallBack}.java and service/CanService.java. Decompiled Java, not live verification.

Explicit service com.hcn.autocan.service.CanService, action com.hcn.autocan.action.DATA_CTRL_SERVICE returns MyBinderData. Descriptor com.hcn.autocan.aidl.ICustomDataServices. Synchronous transactions: 1 String, 2 byte[], 3 register strong binder, 4 unregister strong binder. Callback descriptor com.hcn.autocan.aidl.ICustomDataCallBack: 1 String, 2 byte[]. All use interface token and reply exception handling.

MyBinderData forwards TX to dealDataCtrlString/dealDataCtrlByte; both only log values. No UART send in these methods. updateDataMsgByte/String iterate registered callbacks; no calls found in inspected Mazda_RaiseDataDecorder or CanDataBaseDecorder. Global call sites and exported/permission policy remain unverified.

Candidate architecture: LSPosed hook scoped to AutoCan, exact BK control validation at dealDataCtrlByte, forward via existing stock sendData after verifying packing contract and update/profile guards. RX at onUnpackData, exact BK report validation, callback delivery with caller authorization, bounded asynchronous dispatch and lifecycle handling. Do not expose arbitrary raw writes or assume Binder registration grants permission. Stock UART remains exclusively owned by AutoCan. Flyaudio transaction IDs and char[] are incompatible. No live transport implemented or tested yet.
