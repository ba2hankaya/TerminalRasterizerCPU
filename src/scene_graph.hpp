#ifndef SCENEGRAPHDEF
#define SCENEGRAPHDEF

#include <vector>
#include "object.hpp"

class SceneGraph
{
public:
    int addObject(Object* obj, int parentIndex = -1);
    void updateDirty();
    std::vector<Object*> getAllObjects() const;
    std::vector<int> parentIndices() const ;
private:
    std::vector<Object*> objects;
    std::vector<int> _parentIndices;
};

#endif // SCENEGRAPHDEF
