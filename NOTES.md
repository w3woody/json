Notes:

1. In the readme, document the fact that this requires interoperability mode. That is, document that it must be compiled with C++17 or greater, that a Swift Package requires '.interoperabilityMode(.Cxx)' to be set on the target consuming this, that an XCode project needs 'C++ and Objective-C Interoperability' to be set for C++. (i.e. SWIFT_OBJC_INTEROP_MODE = objcxx, default is objc)
2. 
