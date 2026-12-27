#ifndef LOADER_RTTI_TYPES_H
#define LOADER_RTTI_TYPES_H

/* Synthesized GNU v2 C++ RTTI class hierarchy declarations. */

class DiskFileName;
class FileName_Base;
class HostFileName;
class MCardFileName;
namespace ImageLoader {
    class DiskSource;
    class HostSource;
    class MCardSource;
    class Source;
    template <unsigned int N0, unsigned int N1> class MCardSource_;
} /* namespace ImageLoader */
namespace pdistd {
    class Allocator;
    class PrintFormatTargetBase;
} /* namespace pdistd */

class FileName_Base {
public:
    virtual void _rtti_key();
};

class HostFileName : public ::FileName_Base {
public:
    virtual void _rtti_key();
};

class MCardFileName : public ::FileName_Base {
public:
    virtual void _rtti_key();
};

class DiskFileName : public ::FileName_Base {
public:
    virtual void _rtti_key();
};

namespace ImageLoader {
    class Source {
    public:
        virtual void _rtti_key();
    };
} /* namespace ImageLoader */

namespace ImageLoader {
    class HostSource : public ::ImageLoader::Source {
    public:
        virtual void _rtti_key();
    };
} /* namespace ImageLoader */

namespace ImageLoader {
    class DiskSource : public ::ImageLoader::Source {
    public:
        virtual void _rtti_key();
    };
} /* namespace ImageLoader */

namespace ImageLoader {
    class MCardSource : public ::ImageLoader::Source {
    public:
        virtual void _rtti_key();
    };
} /* namespace ImageLoader */

namespace ImageLoader {
    template <unsigned int N0, unsigned int N1>
    class MCardSource_ : public ::ImageLoader::MCardSource {
    public:
        virtual void _rtti_key();
    };
} /* namespace ImageLoader */

namespace pdistd {
    class Allocator {
    public:
        virtual void _rtti_key();
    };
} /* namespace pdistd */

namespace pdistd {
    class PrintFormatTargetBase {
    public:
        virtual void _rtti_key();
    };
} /* namespace pdistd */


#endif /* LOADER_RTTI_TYPES_H */
