# 📄 Development Guide - Extending the Extension

This document explains how to extend the MongoDB extension with new features.

---

## 🏗️ Code Structure

### mongo_client.h - Headers and Interfaces

```cpp
class MongoClient : public RefCounted {
    GDCLASS(MongoClient, RefCounted);  // Macro that registers the class in Godot
    
private:
    // Static data - shared between all instances
    static mongocxx::instance instance;
    
    // Instance data
    std::unique_ptr<mongocxx::client> client;
    std::string db_name;
    bool connected;
    std::string last_error;

protected:
    // Registers methods in Godot
    static void _bind_methods();

public:
    // Constructor/Destructor
    MongoClient();
    ~MongoClient();
};
```

### mongo_client.cpp - Implementation

```cpp
// 1. Declare static instance
mongocxx::instance MongoClient::instance{};

// 2. Register methods that Godot can call
void MongoClient::_bind_methods() {
    ClassDB::bind_method(D_METHOD("connect", "uri", "database"), 
        &MongoClient::connect);
}

// 3. Implement the methods
bool MongoClient::connect(String uri, String database) {
    // ...
}
```

---

## ➕ Como Adicionar Nova Funcionalidade

### Exemplo: Adicionar método `bulk_write()`

#### 1️⃣ Adicione ao header (mongo_client.h)

```cpp
public:
    // ... outros métodos ...
    
    // Nova funcionalidade
    Array bulk_write(String collection, Array operations);
```

#### 2️⃣ Registre em _bind_methods() (mongo_client.cpp)

```cpp
void MongoClient::_bind_methods() {
    // ... outros getMethod calls ...
    
    ClassDB::bind_method(D_METHOD("bulk_write", "collection", "operations"), 
        &MongoClient::bulk_write);
}
```

#### 3️⃣ Implemente o método (mongo_client.cpp)

```cpp
Array MongoClient::bulk_write(String collection, Array operations) {
    Array result_array;
    
    if (!is_connected()) {
        return result_array;
    }
    
    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];
        
        // Construir operações
        std::vector<mongocxx::model::write> write_ops;
        
        for (int i = 0; i < operations.size(); i++) {
            Dictionary op = operations[i];
            String type = op.get("type", "");
            
            if (type == "insert") {
                String doc_str = var_to_str(op.get("document", {}));
                auto doc_json = bsoncxx::from_json(doc_str.utf8().get_data());
                write_ops.push_back(mongocxx::model::insert_one(doc_json.view()));
            }
            else if (type == "update") {
                String query_str = var_to_str(op.get("query", {}));
                String update_str = var_to_str(op.get("update", {}));
                
                auto query_json = bsoncxx::from_json(query_str.utf8().get_data());
                auto update_json = bsoncxx::from_json(update_str.utf8().get_data());
                
                write_ops.push_back(
                    mongocxx::model::update_one(query_json.view(), update_json.view())
                );
            }
        }
        
        auto result = coll.bulk_write(write_ops);
        
        if (result) {
            result_array.append(result->inserted_count());
            result_array.append(result->updated_count());
            result_array.append(result->deleted_count());
        }
    } catch (const std::exception& e) {
        last_error = e.what();
    }
    
    return result_array;
}
```

#### 4️⃣ Use em GDScript

```gdscript
var operations = [
    {"type": "insert", "document": {"name": "Player1"}},
    {"type": "update", "query": {"name": "Player1"}, "update": {"$set": {"level": 2}}}
]

var result = mongo.bulk_write("players", operations)
print(f"Inserted: {result[0]}, Updated: {result[1]}, Deleted: {result[2]}")
```

---

## 🔄 Common Patterns

### Pattern 1: Query Builder

```cpp
// Helper to build complex queries
class QueryBuilder {
    bsoncxx::document::value build_query(Dictionary gdscript_query) {
        auto builder = bsoncxx::builder::stream::document{};
        
        for (int i = 0; i < gdscript_query.keys().size(); i++) {
            String key = gdscript_query.keys()[i];
            Variant value = gdscript_query[key];
            
            if (value.get_type() == Variant::DICTIONARY) {
                // Handle operators like $gt, $lt, etc
                Dictionary operators = value;
                // ...
            } else {
                builder << key.utf8().get_data() << value;
            }
        }
        
        return builder << finalize;
    }
};
```

### Pattern 2: Connection Pooling

```cpp
class MongoConnectionPool {
    std::vector<std::shared_ptr<mongocxx::client>> pool;
    std::mutex mutex;
    int max_size = 10;
    
public:
    std::shared_ptr<mongocxx::client> acquire() {
        std::lock_guard<std::mutex> lock(mutex);
        
        if (!pool.empty()) {
            auto client = pool.back();
            pool.pop_back();
            return client;
        }
        
        return std::make_shared<mongocxx::client>(
            mongocxx::uri("mongodb://localhost:27017")
        );
    }
    
    void release(std::shared_ptr<mongocxx::client> client) {
        std::lock_guard<std::mutex> lock(mutex);
        
        if (pool.size() < max_size) {
            pool.push_back(client);
        }
    }
};
```

### Pattern 3: Async Operations

```cpp
// Future support (C++20)
std::future<Dictionary> MongoClient::find_one_async(
    String collection, 
    Dictionary query) {
    
    return std::async(std::launch::async, [this, collection, query]() {
        return find_one(collection, query);
    });
}

// In GDScript:
# var future = mongo.find_one_async("players", {"name": "Hero"})
# await future  # Wait for completion
```

---

## 🦧 Testing Compatibility

### Build with Debug Symbols

```bash
scons platform=linux target=template_debug arch=x86_64
```

### GDB for Debugging

```bash
gdb --args godot4 -e
# (gdb) run
# (gdb) bt  # backtrace
```

### AddressSanitizer (Memory Leaks)

```bash
scons CCFLAGS="-fsanitize=address -g"
```

---

## 📚 Referências de Binding

### Tipos Suportados

| C++ | GDScript | Exemplo |
|-----|----------|---------|
| `bool` | `bool` | `true` |
| `int32_t` | `int` | `42` |
| `int64_t` | `int` | `1000000000` |
| `float` | `float` | `3.14` |
| `const String&` | `String` | `"Hello"` |
| `Dictionary` | `Dictionary` | `{"key": value}` |
| `Array` | `Array` | `[1, 2, 3]` |
| `Ref<T>` | Custom Object | `MongoClient.new()` |

### Binding Methods

```cpp
// Sem argumentos
ClassDB::bind_method(D_METHOD("method"), &ClassName::method);

// Com argumentos
ClassDB::bind_method(D_METHOD("method", "arg1", "arg2"), 
    &ClassName::method);

// Com valores padrão
ClassDB::bind_method(D_METHOD("method", "arg1", "arg2"), 
    &ClassName::method, DEFVAL("default_value"));

// Property
ClassDB::bind_method(D_METHOD("get_value"), &ClassName::get_value);
ClassDB::bind_method(D_METHOD("set_value", "value"), &ClassName::set_value);
ClassDB::add_property("property_name", "set_value", "get_value");
```

---

## 🔧 Troubleshooting de Build

### Erro: "mongocxx/client.hpp: No such file or directory"

**Solução:**
```bash
pkg-config --cflags libmongocxx
# Se vazio, instale: sudo apt install libmongocxx-dev
```

### Erro: "undefined reference to 'mongocxx::client'"

**Solução:**
```bash
# Verificar link
g++ -o test test.cpp $(pkg-config --cflags --libs libmongocxx)

# Ou adicione ao SConstruct:
env.Append(LIBS=["mongocxx", "bsoncxx"])
```

### Erro: "ModuleInitializationLevel not recognized"

**Solução:** Atualize godot-cpp para 4.x estável
```bash
cd godot-cpp
git fetch origin
git checkout 4.1
```

---

## 🚀 Advanced Optimizations

### 1. SIMD for data conversion

```cpp
#include <emmintrin.h>  // SSE2

// Vectorized operations for batch processing
```

### 2. Memory-mapped I/O

```cpp
// For very large operations
auto cursor = coll.find({});
cursor.batch_size(10000);  // Process in batches
```

### 3. Lazy evaluation

```cpp
// Don't execute query until really needed
auto lazy_cursor = coll.find({});
// Query only happens when we iterate
```

---

## 📋 Implementation Checklist

- [ ] Add the declaration in `.h`
- [ ] Add `ClassDB::bind_method()` in `_bind_methods()`
- [ ] Implement the function in `.cpp`
- [ ] Handle exceptions with try-catch
- [ ] Update `last_error` on error
- [ ] Test in GDScript
- [ ] Document in comments
- [ ] Add usage example

---

**To contribute, follow these patterns and open a Pull Request!**
