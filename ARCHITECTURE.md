# 🧠 Professional Architecture for MongoDB + Godot 4.6

Document explaining the recommended architecture for MMORPGs with Godot 4.6.

---

## 🏢 Overview

### ❌ DON'T DO THIS (Insecure in Production)

```
┌─────────────┐ DIRECT    ┌──────────┐
│ Godot 4.6   ├──────────→│ MongoDB  │
│ Client      │           └──────────┘
└─────────────┘

⚠️ PROBLEMS:
- Clients have direct DB access
- No centralized authentication
- No data validation
- Vulnerable to MongoDB injection
- No rate limiting
- Data exposed in .apk/.ipa files
```

### ✅ DO THIS (Professional Architecture)

```
┌─────────────┐         ┌─────────────────┐         ┌──────────┐
│ Godot 4.6   ├────────→│ Game Server     ├────────→│ MongoDB  │
│ Client      │ HTTP    │ (Node/Go/C++)   │ Driver  │          │
└─────────────┘ JWT     └─────────────────┘         └──────────┘
                        │ Authentication  │
                        │ Validation      │
                        │ Rate Limiting   │
```

---

## 🎯 When to Use Direct Extension

### ✅ Valid Cases

1. **Admin Tools**
   - GM Tools
   - Admin Panels
   - Debug Consoles

2. **Prototyping and Development**
   - Testing data patterns
   - Rapid prototyping
   - Local environment

3. **Godot Server (Headless)**
   - Server written in Godot/C++
   - Backend applications

4. **Offline Applications**
   - Content editor
   - Design tools
   - Mobile app with local database

---

## 🏢 Recommended Architecture for Real MMORPG

### 1️⃣ Client Layer (Godot 4.6)

```
┌────────────────────────────────────┐
│      Godot 4.6 Game Client         │
├────────────────────────────────────┤
│ • Game Logic                       │
│ • Rendering                        │
│ • Input Handling                   │
│ • Network Communication (HTTP)     │
│ • Cache Manager (Local)            │
│ • Serialization                    │
└────────────────────────────────────┘
         ↓ JSON/REST/WebSocket
```

### 2️⃣ API Layer (Node.js/Go/Python)

```
┌────────────────────────────────────┐
│      Game Server (Stateless)       │
├────────────────────────────────────┤
│ ✅ Authentication (JWT)            │
│ ✅ Authorization (RBAC)            │
│ ✅ Input Validation                │
│ ✅ Business Logic                  │
│ ✅ Rate Limiting                   │
│ ✅ Logging & Monitoring            │
│ ✅ Cache Layer (Redis)             │
│ ✅ Database Abstraction            │
│ ✅ Error Handling                  │
└────────────────────────────────────┘
         ↓ MongoDB Driver
```

### 3️⃣ Data Layer (MongoDB)

```
┌────────────────────────────────────┐
│        MongoDB Cluster             │
├────────────────────────────────────┤
│ • Replication                      │
│ • Sharding                         │
│ • Automatic Backup                 │
│ • Optimized Indexes                │
│ • Schema Validation                │
└────────────────────────────────────┘
```

---

## 🔐 Authentication Flow (JWT)

```
1. LOGIN
┌─────────┐
│ Client  │ → POST /auth/login {"user", "password"}
└─────────┘         ↓
                ┌──────────┐
                │ Server   │ Hash password, validate
                └──────────┘
                    ↓
            ← JWT { sub: user_id, exp: ... }

2. AUTHENTICATED REQUEST
┌─────────┐
│ Client  │ → GET /players/me {"Authorization": "Bearer JWT"}
└─────────┘         ↓
                ┌──────────┐
                │ Server   │ Verify JWT, extract user_id
                └──────────┘
                    ↓
            ← { player_data }
```

---

## 📊 Recommended Data Model

### Collection: players

```javascript
{
  _id: ObjectId,
  user_id: "auth0|xyz",              // Reference to auth provider
  name: "HeroName",
  level: 25,
  experience: 45000,

  // Stats
  health: 100,
  mana: 50,
  stamina: 100,

  // Position and Movement
  position: {
    x: 1234.5,
    y: 567.8,
    z: 89.1,
    realm_id: "overworld_1"
  },

  // Social
  guild_id: ObjectId,
  friends: [ObjectId, ObjectId],
  blocked: [ObjectId],

  // Inventory
  inventory_id: ObjectId,            // Reference to separate collection
  equipment: {
    head: ObjectId,
    chest: ObjectId,
    legs: ObjectId
  },

  // Timestamps
  created_at: ISODate,
  updated_at: ISODate,
  last_login: ISODate,
  last_logout: ISODate,

  // State
  is_online: true,
  is_admin: false,
  is_banned: false,
  ban_reason: null
}
```

### Collection: inventory

```javascript
{
  _id: ObjectId,
  player_id: ObjectId,
  items: [
    {
      item_id: ObjectId,
      slot: 0,
      quantity: 1,
      durability: 100,
      enchantments: [...]
    }
  ],
  updated_at: ISODate
}
```

### Collection: items (Catalog)

```javascript
{
  _id: ObjectId,
  name: "Iron Sword",
  rarity: "common",
  type: "weapon",
  damage: 15,
  weight: 5,
  value: 100,
  description: "A basic iron sword"
}
```

---

## 🚀 Example: REST API in Node.js

```javascript
// server.js with Express
const express = require('express');
const jwt = require('jsonwebtoken');
const { MongoClient } = require('mongodb');

const app = express();
const mongodb = new MongoClient('mongodb://localhost:27017');

// Authentication middleware
app.use((req, res, next) => {
  const token = req.headers.authorization?.split(' ')[1];

  if (!token) return res.status(401).json({error: 'No token'});

  try {
    const decoded = jwt.verify(token, 'SECRET');
    req.user_id = decoded.sub;
    next();
  } catch {
    res.status(401).json({error: 'Invalid token'});
  }
});

// GET player info
app.get('/api/players/me', async (req, res) => {
  const db = mongodb.db('mmorpg');
  const player = await db.collection('players')
    .findOne({_id: ObjectId(req.user_id)});

  res.json(player);
});

// POST update player level
app.post('/api/players/level-up', async (req, res) => {
  const db = mongodb.db('mmorpg');

  const result = await db.collection('players').updateOne(
    {_id: ObjectId(req.user_id)},
    {
      $inc: {level: 1, experience: -10000},
      $set: {health: 100, updated_at: new Date()}
    }
  );

  res.json({success: result.modifiedCount > 0});
});

app.listen(3000, () => console.log('Server running'));
```

---

## 🔌 Using Extension in Godot 4.6 Server (Valid)

If the server is in Godot/C++:

```gdscript
# server.gd
extends Node

var mongo = MongoClient.new()

func _ready():
    if mongo.connect("mongodb://localhost:27017", "mmorpg"):
        print("✅ Server connected to MongoDB")

func handle_player_login(player_name: String):
    var player = mongo.find_one("players", {"name": player_name})
    return player

func save_player_state(player_id: String, state: Dictionary):
    mongo.update_one("players",
        {"_id": {"$oid": player_id}},
        {"$set": state}
    )
```

---

## 📊 Recommended Indexes (Performance)

```javascript
// In MongoDB:

// Players
db.players.createIndex({user_id: 1}, {unique: true});
db.players.createIndex({name: 1}, {unique: true});
db.players.createIndex({is_online: 1, updated_at: -1});
db.players.createIndex({guild_id: 1});

// Inventory
db.inventory.createIndex({player_id: 1}, {unique: true});

// Items
db.items.createIndex({name: 1});
db.items.createIndex({type: 1, rarity: 1});
```

---

## 🛡️ Security: Checklist

- [ ] **Authentication**: JWT + Refresh tokens
- [ ] **Validation**: Validate ALL inputs on server
- [ ] **Rate Limiting**: Max 100 req/min per IP
- [ ] **Sanitization**: Escape MongoDB queries (NoSQL injection)
- [ ] **HTTPS**: Never HTTP in production
- [ ] **CORS**: Limit allowed domains
- [ ] **Data Encryption**: Encrypt sensitive data (PII)
- [ ] **Audit Logs**: Record admin actions
- [ ] **Ban System**: Blacklist accounts/IPs
- [ ] **DDoS Protection**: Firewall/LoadBalancer
- [ ] **Secrets Management**: Use .env, not hardcode

---

## ⚡ Performance: Optimizations

### Cache Strategy

```
Browser Cache (5 min)
            ↓
Server Redis Cache (30 min)
            ↓
Database Query
```

### Connection Pooling

```javascript
// Node.js with connection pool
const pool = new MongoClient(url, {
  maxPoolSize: 50,
  minPoolSize: 10
});
```

### Query Optimization

```javascript
// ❌ Bad: No index
db.players.find({is_online: true})

// ✅ Good: With index
db.players.createIndex({is_online: 1})
db.players.find({is_online: true})

// ✅ Better: Field projection
db.players.find({is_online: true}, {projection: {name: 1, level: 1}})
```

---

## 📈 Scalability

### Replication (3 nodes)

```
Primary (write) → Secondary (read) → Secondary (read)
                                    ↓ failover
```

### Sharding

```
Shard 1: players A-H
Shard 2: players I-P
Shard 3: players Q-Z
```

---

## 🔄 CI/CD Pipeline Recommended

```
Code Push → Test → Build → Deploy to Staging → Deploy to Production
            ↓       ↓         ↓                  ↓
          Coverage Lint  DockerBuild        BlueGreen
                                            Deployment
```

---

## 📚 References

- [OWASP MongoDB Injection](https://owasp.org/www-community/attacks/Database_Attacks)
- [MongoDB Security Checklist](https://docs.mongodb.com/manual/security/)
- [JWT Best Practices](https://tools.ietf.org/html/rfc8949)
- [12 Factor App](https://12factor.net/)
- [Godot 4.6 Server Architecture](https://docs.godotengine.org/en/stable/)

---

**For professional projects, always use client-server architecture.**
