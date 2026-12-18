#ifndef SCENEGRAPHDEF
#define SCENEGRAPHDEF

#include <vector>
#include "object.hpp"

class SceneGraph
{
public:
    int addObject(Object* obj, int parentIndex = -1);
    void updateDirty();
    const std::vector<Object*>& getAllObjects() const;
    const std::vector<int>& parentIndices() const ;
private:
    std::vector<Object*> objects;
    std::vector<int> _parentIndices;
};

inline const std::vector<Object*>& SceneGraph::getAllObjects() const
{
    return objects;
};
inline const std::vector<int>& SceneGraph::parentIndices() const 
{
    return _parentIndices;
};

#endif // SCENEGRAPHDEF
