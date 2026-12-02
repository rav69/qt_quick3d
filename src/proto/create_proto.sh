#!/bin/bash

# delete
rm -f protocol.grpc.pb.cpp
rm -f protocol.pb.cpp
rm -f protocol.grpc.pb.h
rm -f protocol.pb.h

# protoc --cpp_out=. --grpc_out=. --plugin=protoc-gen-grpc=`which grpc_cpp_plugin` proto/protocol.proto
protoc --cpp_out=. --grpc_out=. --plugin=protoc-gen-grpc=`which grpc_cpp_plugin` protocol.proto
echo "Файлы созданы!"

# cd proto/
mv protocol.grpc.pb.cc protocol.grpc.pb.cpp
mv protocol.pb.cc protocol.pb.cpp
echo "Файлы переименованы!"
echo "- protocol.grpc.pb.cc ? protocol.grpc.pb.cpp"
echo "- protocol.pb.cc ? protocol.pb.cpp"

# sed -i 's|proto/||g' protocol.grpc.pb.cpp
# sed -i 's|proto/||g' protocol.grpc.pb.h
# sed -i 's|proto/||g' protocol.pb.cpp
# sed -i 's|proto/||g' protocol.pb.h
# echo "Из файлов удалена строка 'proto/'"