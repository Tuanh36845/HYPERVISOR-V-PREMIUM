const express = require('express');
const bodyParser = require('body-parser');
const admin = require('firebase-admin');
const crypto = require('crypto');

// --- CONFIGURATION ---
const PORT = process.env.PORT || 3000;
// IMPORTANT: Set these environment variables in your deployment environment (e.g., Vercel, Heroku)
const ADMIN_PASSWORD = process.env.ADMIN_PASSWORD || 'ss%sN4$gD$!k8MgY(c.JTAOyI9HB';
// Place your service account key file in the same directory and name it 'serviceAccountKey.json'
const serviceAccount = require('./serviceAccountKey.json');

// --- INITIALIZATION ---
const app = express();
app.use(bodyParser.json());

admin.initializeApp({
  credential: admin.credential.cert(serviceAccount)
});

const db = admin.firestore();

// --- AUTHENTICATION MIDDLEWARE ---
const authMiddleware = (req, res, next) => {
  const authHeader = req.headers['authorization'];
  if (!authHeader || authHeader !== ADMIN_PASSWORD) {
    return res.status(401).json({ error: 'Unauthorized: Invalid admin password.' });
  }
  next();
};

// --- API ROUTES ---
app.post('/create-keys', authMiddleware, async (req, res) => {
  const { count, durationHours } = req.body;

  if (!count || !durationHours || count <= 0 || durationHours <= 0) {
    return res.status(400).json({ error: 'Invalid count or durationHours.' });
  }

  try {
    const licensesRef = db.collection('Licenses');
    const batch = db.batch();

    for (let i = 0; i < count; i++) {
      // Use crypto for cryptographically strong random key generation
      const randomPart = crypto.randomBytes(6).toString('hex').toUpperCase();
      const newKey = `KEY-${Date.now()}-${randomPart}`;
      const docRef = licensesRef.doc(newKey);
      batch.set(docRef, {
        Status: 'Inactive',
        Duration: durationHours,
        Bound_HWID: null,
        ExpiryTime: null,
        Reseller_ID: 'AdminApiServer'
      });
    }

    await batch.commit();
    res.status(200).json({ success: true, message: `Successfully created ${count} keys.` });
  } catch (error) {
    res.status(500).json({ error: 'Failed to create keys in Firestore.', details: error.message });
  }
});

app.post('/ban-key', authMiddleware, async (req, res) => {
    const { licenseKey } = req.body;
    if (!licenseKey) return res.status(400).json({ error: 'licenseKey is required.' });

    try {
        const docRef = db.collection('Licenses').doc(licenseKey);
        await docRef.update({ Status: 'Banned' });
        res.status(200).json({ success: true, message: `Key ${licenseKey} has been banned.` });
    } catch (error) {
        res.status(500).json({ error: 'Failed to ban key.', details: error.message });
    }
});

app.post('/delete-key', authMiddleware, async (req, res) => {
    const { licenseKey } = req.body;
    if (!licenseKey) return res.status(400).json({ error: 'licenseKey is required.' });

    try {
        const docRef = db.collection('Licenses').doc(licenseKey);
        await docRef.delete();
        res.status(200).json({ success: true, message: `Key ${licenseKey} has been deleted.` });
    } catch (error) {
        res.status(500).json({ error: 'Failed to delete key.', details: error.message });
    }
});


app.listen(PORT, () => {
  console.log(`Admin API Server is running on port ${PORT}`);
});
