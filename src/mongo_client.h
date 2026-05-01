#ifndef MONGO_CLIENT_H
#define MONGO_CLIENT_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/array.hpp>

#include <mongocxx/client.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/uri.hpp>
#include <mongocxx/options/client.hpp>

using namespace godot;

class MongoClient : public RefCounted {
    GDCLASS(MongoClient, RefCounted);

private:
    static mongocxx::instance instance;
    std::unique_ptr<mongocxx::client> client;
    std::string db_name;
    bool connected;

protected:
    static void _bind_methods();

public:
    MongoClient();
    ~MongoClient();

    // Connection
    bool connect(String uri, String database);
    bool is_connected();
    void disconnect();

    // Basic operations
    Dictionary find_one(String collection, Dictionary query);
    Array find_many(String collection, Dictionary query, int32_t limit = 0);
    bool insert_one(String collection, Dictionary document);
    Array insert_many(String collection, Array documents);
    bool update_one(String collection, Dictionary query, Dictionary update);
    bool delete_one(String collection, Dictionary query);
    int64_t delete_many(String collection, Dictionary query);
    int64_t count_documents(String collection, Dictionary query);

    // Utilities
    Dictionary create_object_id();
    String get_last_error();

private:
    std::string last_error;
    static bsoncxx::document::value dict_to_bson(const Dictionary& dict);
    static bsoncxx::array::value array_to_bson(const Array& arr);
    static Dictionary bson_to_dict(const bsoncxx::document::view& view);
};

#endif
