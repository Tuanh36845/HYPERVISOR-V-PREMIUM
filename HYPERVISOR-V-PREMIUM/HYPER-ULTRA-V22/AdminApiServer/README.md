# Admin API Server

This server provides a secure backend for the Admin Tool, protecting your Firebase service account key.

## Setup & Deployment

1.  **Install Dependencies:**
    ```bash
    npm install
    ```

2.  **Add Firebase Credentials:**
    Place your `serviceAccountKey.json` file in this directory.

3.  **Set Environment Variables:**
    You MUST set the following environment variable in your deployment environment (e.g., Vercel, Heroku):
    *   `ADMIN_PASSWORD`: A strong, secret password that your Admin Tool client will use to authenticate.

4.  **Run Locally:**
    ```bash
    node index.js
    ```

## IMPORTANT: Security Implementation for License Server (Vercel)

To complete the replay attack protection, you must **update your main license server code on Vercel**. The client now sends a `timestamp` with every request. Your server must validate it.

### Example Logic (Node.js/Express)

Add this logic to your `/activate` and `/check` endpoints after decrypting the payload:

```javascript
// After decrypting the payload...
const decryptedPayload = JSON.parse(decryptedJsonString);
const { licenseKey, hwid, version, timestamp } = decryptedPayload;

// 1. Get the current server timestamp (in seconds)
const currentTimestamp = Math.floor(Date.now() / 1000);

// 2. Check if the timestamp is recent (e.g., within 30 seconds)
const thirtySeconds = 30;
if (!timestamp || Math.abs(currentTimestamp - timestamp) > thirtySeconds) {
    return res.status(408).json({
        error: 'Request timed out or is invalid. Please check your system clock.'
    });
}

// 3. If the timestamp is valid, proceed with the rest of your logic...
// ...
```
