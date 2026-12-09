# PS5ToNet Setup Guide — Connecting Your PS5 to Custom Server

## Overview

This guide walks you through setting up the custom server at **192.168.68.40** and connecting your PlayStation 5 to use it instead of Sony's official services.

---

## Prerequisites

- A computer/server with IP address `192.168.68.40` on your local network
- CMake 3.20+ installed on the server machine
- Access to build and run the custom server application
- PS5 firmware version 13.x (tested versions: 13.00–13.70)

---

## Step 1: Build the Server

### On Linux/Mac

```bash
cd /path/to/PS5ToNet
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### On Windows (PowerShell)

```powershell
cd F:\tools\PS5ToNet
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

---

## Step 2: Configure Environment Variables

Create a `.env` file in the project root with your settings:

```bash
cp .env.example .env
# Edit .env with your configuration
```

### Required Settings

| Variable | Description | Example Value |
|----------|-------------|---------------|
| `SERVER_IP` | Your server's IP address | `192.168.68.40` |
| `SERVER_PORT` | Port for WebSocket connections | `8080` |
| `DATABASE_PATH` | SQLite database file path | `party_system.db` |
| `JWT_SECRET` | Secret key for token generation | `<generate-strong-key>` |
| `VOICE_PORT` | UDP port for voice streaming | `7500` |

### Generate JWT Secret (Linux/Mac)

```bash
openssl rand -base64 32
# Copy the output to your .env file as JWT_SECRET value
```

### Generate JWT Secret (Windows PowerShell)

```powershell
-join ((65..90)+(-65)..(90..122)) | ConvertTo-SecureString | Get-DecryptedText
# Or simpler:
$secure = New-Object -TypeName System.Security.SecureString
Add-Type -AssemblyName System.Web
[System.Web.HttpUtility]::Decode($([System.Convert]::ToBase64String([System.IO.MemoryStream]::new((New-Object byte[] 32) | Get-Random)))
```

---

## Step 3: Start the Server

### Linux/Mac

```bash
cd build
./ps5_udpvoice &
# Or run in foreground for debugging:
./ps5_udpvoice
```

### Windows (PowerShell)

```powershell
cd F:\tools\PS5ToNet\build
.\ps5_udpvoice.exe &  # Run in background
# Or without & to see output:
.\ps5_udpvoice.exe
```

The server will start listening on `192.168.68.40:8080`.

---

## Step 4: Verify Server is Running

### Check WebSocket Endpoint

Open a browser or use curl to test the notification endpoint:

```bash
curl http://192.168.68.40:8080/health
# Should return server status information
```

### Test Database Connection

```bash
sqlite3 party_system.db "SELECT name FROM sqlite_master WHERE type='table';"
# Should list all database tables
```

---

## Step 5: Configure PS5 Network Settings

### Ensure PS5 Can Reach Server

1. Go to **Settings** → **Network** → **Set Up Internet Connection**
2. Select your network (Wi-Fi or LAN)
3. Test internet connection — should succeed
4. Note the PS5's IP address for firewall configuration if needed

### Firewall Configuration

Ensure port `8080` is open on your router/firewall:

```bash
# On Linux server, allow incoming connections:
sudo ufw allow 8080/tcp
sudo ufw enable

# Or configure Windows Firewall:
netsh advfirewall firewall add rule name="PS5ToNet WebSocket" dir=in action=allow protocol=TCP localport=8080
```

---

## Step 6: Test PS5-to-Server Connection

### Method 1: Direct HTTP Request from PS5 Browser (if available)

Some PS5 models have a built-in browser. Try accessing:

```
http://192.168.68.40:8080/health
```

### Method 2: Network Ping Test

From another device on the same network, ping your PS5 to verify connectivity:

```bash
ping <PS5_IP_ADDRESS>
```

---

## Step 7: Run Integration Tests

Execute the test suite to validate all components:

```bash
ctest --output-on-failure
# Or from build directory:
./tests/test_runner.exe
```

Expected results:
- ✅ Session creation tests pass
- ✅ Join/leave operations work correctly  
- ✅ Message sending/receiving functional
- ✅ WebSocket notifications delivered in real-time

---

## Troubleshooting

### Server Won't Start

**Symptom**: `ps5_udpvoice` fails to launch with error messages

**Solutions**:
1. Check if port 8080 is already in use: `netstat -ano | findstr :8080`
2. Verify database path exists or will be created automatically
3. Check logs in build directory for detailed errors

### PS5 Cannot Connect to Server

**Symptom**: Network requests timeout when trying to reach 192.168.68.40

**Solutions**:
1. Verify server IP is reachable from other devices: `ping 192.168.68.40`
2. Check router firewall rules allow port 8080
3. Ensure PS5 and server are on same subnet (or configure routing)

### Database Errors

**Symptom**: SQLite errors when creating sessions/messages

**Solutions**:
1. Delete existing database: `rm party_system.db`
2. Restart server — it will recreate the database with correct schema
3. Check file permissions if running as non-root user

---

## Production Deployment Checklist

- [ ] Server built and tested on target hardware
- [ ] Environment variables configured in `.env` (not committed to git)
- [ ] Database initialized and accessible
- [ ] Firewall rules allow port 8080 from PS5 network range
- [ ] SSL/TLS certificates configured for production use (optional)
- [ ] Rate limiting implemented if needed
- [ ] Backup strategy in place for database
- [ ] Monitoring/logging configured

---

## Security Considerations

1. **JWT Secret**: Use a strong, randomly generated secret (minimum 32 characters)
2. **Token Expiry**: Set reasonable token expiry times (`TOKEN_EXPIRY_SECONDS`)
3. **Database Encryption**: Consider encrypting the SQLite database file at rest
4. **Network Isolation**: Place PS5 and server on same VLAN for security
5. **Regular Updates**: Keep dependencies updated to patch vulnerabilities

---

## Next Steps After Setup

1. **Monitor Logs**: Check `build/*.log` for runtime issues
2. **Test Voice Streaming**: Verify UDP voice packets flow correctly
3. **Validate Interceptor**: Confirm NP calls redirect to local service
4. **Document Customizations**: Record any firmware-specific adjustments needed

---

## Support and Documentation

- **API Reference**: See `src/party_system.hpp` for function documentation
- **Database Schema**: Review `src/databaseschema/schema.sql`
- **WebSocket Protocol**: Refer to notification service implementation
- **Troubleshooting Guide**: Additional tips in project repository issues

---

## License

This project is derived from Sony's `SceShellCore` reverse engineering analysis.  
Use at your own risk — ensure compliance with applicable laws and terms of service.
