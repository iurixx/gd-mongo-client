# 🚀 Quick Start Guide

Get started in 5 minutes!

---

## ⚡ Quick Installation (Linux)

### 1. Install dependencies

```bash
sudo apt update
sudo apt install build-essential scons python3 libmongocxx-dev libbsoncxx-dev pkg-config git
```

### 2. Clone or prepare the project

```bash
cd /path/to/gd-mongo-client
```

### 3. Setup and Build

```bash
./build.sh setup  # Download godot-cpp 4.6
./build.sh build  # Compile extension
```

### Ready! ✅

If everything went well, you'll see:
```
✅ Build complete! Output: bin/mongodb_extension.so
-rw-r--r-- 1 user group XXX bin/mongodb_extension.so
```

---

## 🎮 Using in Godot 4.6

### 1. Copy to your Godot project

```bash
# In your Godot project folder
mkdir -p res://addons/mongodb_extension/bin

# Copy .gdextension file
cp /path/to/gd-mongo-client/mongodb_extension.gdextension res://addons/

# Copy compiled .so file
cp /path/to/gd-mongo-client/bin/mongodb_extension.so res://addons/mongodb_extension/bin/
```

### 2. Basic script

```gdscript
# players_manager.gd
extends Node

var mongo = MongoClient.new()

func _ready():
    # Connect
    if mongo.connect("mongodb://localhost:27017", "my_game"):
        print("✅ Connected!")
        
        # Insert
        mongo.insert_one("players", {
            "name": "Player1",
            "level": 1
        })
        
        # Find
        var result = mongo.find_one("players", {"name": "Player1"})
        if result.get("success", false):
            print(result["data"])  # Player JSON
    else:
        print("❌ Error: " + mongo.get_last_error())
```

---

## 🧪 Test Locally

### 1. Start MongoDB (Docker)

```bash
docker run -d -p 27017:27017 mongo:latest
# or
mongod  # if installed locally
```

### 2. Run example

```bash
cd examples
godot4 basic_example.gd
```

---

## 🔗 Main Methods

| Method | Description |
|--------|-------------|
| `connect(uri, db)` | Connect to MongoDB |
| `is_connected()` | Check connection |
| `insert_one(coll, doc)` | Insert document |
| `find_one(coll, query)` | Find one document |
| `find_many(coll, query, limit)` | Find multiple |
| `update_one(coll, query, update)` | Update |
| `delete_one(coll, query)` | Delete |
| `count_documents(coll, query)` | Count docs |

---

## 📝 Practical Examples

### Insert multiple documents

```gdscript
var items = [
    {"name": "Sword", "damage": 10},
    {"name": "Shield", "defense": 5},
    {"name": "Potion", "heal": 20}
]

var ids = mongo.insert_many("items", items)
print(f"Added {ids.size()} items")
```

### Find with filters

```gdscript
# All players with level >= 10
var high_level = mongo.find_many("players", {"level": {"$gte": 10}})

for player_json in high_level:
    print(player_json)
```

### Update with operators

```gdscript
# Increment level by 1
mongo.update_one("players", 
    {"name": "Hero"},
    {"$inc": {"level": 1, "experience": -1000}}
)
```

### Delete

```gdscript
# Delete all players with level < 1
var deleted = mongo.delete_many("players", {"level": {"$lt": 1}})
print(f"Deleted {deleted} players")
```

---

## ⚠️ Important

### Never in Production
- ❌ Don't connect client directly to database
- ❌ Don't expose credentials in code
- ❌ Don't use without authentication

### Valid for:
- ✅ Local development
- ✅ GM Tools/Admin Panel
- ✅ Godot headless server
- ✅ Prototyping

---

## 🆘 Common Issues

### "Connection refused"
```bash
# MongoDB is not running
docker run -d -p 27017:27017 mongo:latest
mongosh  # test connection
```

### "Not connected to database"
```gdscript
# Check connection before using
if mongo.is_connected():
    # do operations
```

### Extension doesn't load in Godot
1. Check that `bin/mongodb_extension.so` exists
2. Check that `mongodb_extension.gdextension` is in `res://addons/`
3. Restart Godot
4. Check Godot console for errors

---

## 📚 Next Steps

1. **Read the complete documentation:** `README.md`
2. **Understand the architecture:** `ARCHITECTURE.md`
3. **Extend the extension:** `DEVELOPMENT.md`
4. **Run complete examples:** `/examples/`

---

## 🔥 Useful Commands

```bash
# Complete build
./build.sh rebuild

# Just check dependencies
./build.sh check-deps

# Clean
./build.sh clean

# See generated header
cat mongodb_extension.gdextension

# Check .so file
file bin/mongodb_extension.so
nm bin/mongodb_extension.so | grep -i mongo

# Test MongoDB connection
mongosh "mongodb://localhost:27017"
```

---

**Happy developing! 🚀**
