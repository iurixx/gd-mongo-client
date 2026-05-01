# 🧠 MongoDB GDExtension for Godot 4.6

A native C++ extension that encapsulates MongoDB access and exposes a clean API for Godot. Professional approach for MMORPGs and applications requiring data persistence.

---

## 📋 Requirements

- **Godot 4.6**
- **C++20** or higher
- **MongoDB C++ Driver** (`mongocxx`)
- **BSON** (`bsoncxx`)
- **SCons** (for build)
- **GCC/Clang** (C++ compiler)

### Installing dependencies (Linux/Ubuntu)

```bash
# MongoDB C++ Driver
sudo apt update
sudo apt install libmongocxx-dev libbsoncxx-dev

# Build tools
sudo apt install build-essential scons pkg-config

# Python (required for SCons)
sudo apt install python3 python3-pip
```

### macOS

```bash
brew install mongo-cxx-driver
brew install scons
```

### Windows

See the [official MongoDB C++ Driver documentation](https://www.mongodb.com/docs/languages/cpp/)

---

## 📁 Project Structure

```
gd-mongo-client/
├── src/
│   ├── mongo_client.h          # Main class header
│   ├── mongo_client.cpp        # Implementation
│   └── register_types.cpp      # Extension registration
├── examples/
│   ├── basic_example.gd        # Basic example
├── bin/                        # Build output
├── SConstruct                  # Build script
├── mongodb_extension.gdextension
└── README.md
```

---

## 🔨 Build

### Step 1: Clone or create the project

```bash
cd /your/workspace/gd-mongo-client
```

### Step 2: Download Godot bindings (optional, if they don't exist)

In the root of your repository.
If you don't have `godot-cpp`, clone from the official repository:

```bash
git clone https://github.com/godotengine/godot-cpp.git
cd godot-cpp
git checkout godot-4.6-stable  # or your Godot version
scons platform=linux
cd ..
```

### Step 3: Compile the extension

```bash
scons
```

This will generate `bin/mongodb_extension.so`

### Verify the compilation

```bash
ls -lh bin/mongodb_extension.so
```

---

## 🎮 Using in Godot

### 1. Copy the extension to your Godot project

```bash
# In your Godot project folder
mkdir -p res://addons/mongodb_extension
cp mongodb_extension.gdextension res://addons/
cp bin/mongodb_extension.so res://bin/
```

### 2. Use in a script

```gdscript
extends Node

var mongo = MongoClient.new()

func _ready():
    # Connect to MongoDB
    if mongo.connect("mongodb://localhost:27017", "my_database"):
        print("✅ Connected!")
        
        # Insert document
        mongo.insert_one("users", {
            "name": "Player 1",
            "level": 1
        })
        
        # Find document
        var result = mongo.find_one("users", {"name": "Player 1"})
        print(result["data"])
    else:
        print("❌ Error: " + mongo.get_last_error())
```

---

## 📚 Complete API

### Connection

```gdscript
# Connect to database
var connected = mongo.connect(uri: String, database: String) -> bool

# Check connection
var is_connected = mongo.is_connected() -> bool

# Disconnect
mongo.disconnect() -> void
```

### Reading

```gdscript
# Find one document
var result: Dictionary = mongo.find_one(collection: String, query: Dictionary) -> Dictionary
# Returns: {"success": bool, "data": String (JSON), "error": String}

# Find multiple documents
var results: Array = mongo.find_many(collection: String, query: Dictionary, limit: int = 0) -> Array
# Returns array of JSON strings

# Count documents
var count: int = mongo.count_documents(collection: String, query: Dictionary) -> int
```

### Writing

```gdscript
# Insert one document
var success = mongo.insert_one(collection: String, document: Dictionary) -> bool

# Insert multiple documents
var ids: Array = mongo.insert_many(collection: String, documents: Array) -> Array

# Update one document
var success = mongo.update_one(collection: String, query: Dictionary, update: Dictionary) -> bool

# Delete one document
var success = mongo.delete_one(collection: String, query: Dictionary) -> bool

# Delete multiple documents
var count: int = mongo.delete_many(collection: String, query: Dictionary) -> int
```

### Utilities

```gdscript
# Create a new ObjectId
var oid: Dictionary = mongo.create_object_id() -> Dictionary
# Returns: {"success": bool, "oid": String}

# Get last error
var error: String = mongo.get_last_error() -> String
```

---

## 🧪 Examples

### Example 1: Basic

```gdscript
var mongo = MongoClient.new()

func _ready():
    mongo.connect("mongodb://localhost:27017", "mmorpg")
    
    mongo.insert_one("players", {
        "name": "Hero",
        "level": 1
    })
    
    var result = mongo.find_one("players", {"name": "Hero"})
    if result.get("success"):
        print("Player: " + result["data"])
```

### Example 2: Find multiple

```gdscript
var players = mongo.find_many("players", {"level": {"$gte": 10}}, 50)
for player_json in players:
    print(player_json)
```

### Example 3: Update with MongoDB operators

```gdscript
var query = {"name": "Hero"}
var update = {
    "$set": {"level": 2, "experience": 1000},
    "$inc": {"health": 10}
}
mongo.update_one("players", query, update)
```

### Example 4: Delete with complex query

```gdscript
var deleted = mongo.delete_many("players", {"level": {"$lt": 1}})
print(f"Deleted {deleted} low-level players")
```

---

## ⚠️ Important Considerations

### ❌ NEVER in Production

Don't connect a Godot client directly to MongoDB in production. Use only for:

* ✅ Admin tools
* ✅ Offline prototypes
* ✅ Game server written in Godot/C++
* ✅ Local development

### 🔐 Recommended Architecture

```
[Godot Client] → [Game Server (Node/Go/C++)] → [MongoDB]
```

### Threading

MongoDB operations are **blocking**. To avoid freezing the UI:

```gdscript
# Use Godot's WorkerThreadPool
var task = WorkerThreadPool.add_task(func(): mongo.find_one(...))
var result = await WorkerThreadPool.wait_for_task_completion(task)
```

### Performance

* Avoid Dictionary → BSON conversion via JSON (slow)
* Use indexes in MongoDB for frequent queries
* Implement caching (Redis) for hot data
* Use connection pooling in production

---

## 🛠️ Troubleshooting

### ❌ "mongo_client.h: No such file or directory"

```bash
# Check if headers are installed
pkg-config --cflags libmongocxx
pkg-config --cflags libbsoncxx
```

### ❌ "undefined reference to 'mongocxx'"

```bash
# Check if libs are linked
pkg-config --libs libmongocxx
pkg-config --libs libbsoncxx
```

### ❌ "Connection refused"

```bash
# Check if MongoDB is running
mongosh "mongodb://localhost:27017"
```

### ❌ Extension does not load in Godot

1. Check if `.so` file exists and is executable
2. Confirm Godot 4.x compatibility
3. Check Godot logs in `Output` console

---

## 📖 References

- [Godot GDExtension Docs](https://docs.godotengine.org/en/stable/tutorials/scripting/gdextension/index.html)
- [MongoDB C++ Driver](https://www.mongodb.com/docs/languages/cpp/)
- [BSON C++](https://mongocxx.org/api/current/bsoncxx/)
- [MongoDB Query Language](https://docs.mongodb.com/manual/reference/operator/query/)

---

## 📝 License

MIT License - Use freely in your projects!

---

**Developed for professional MMO projects in Godot 4.x**
