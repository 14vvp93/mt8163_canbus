# LCD command boundary

Stock command 07 body: LEN 15, CMD 7, twelve printable ASCII bytes padded with spaces. FD header and checksum belong to stock PacketManager. Pure Java validation and regression added. No LCD transmission or overlay activated yet; stock text capture and restoration remain pending.
