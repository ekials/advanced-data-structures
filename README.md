# Advanced Data Structures

C++ implementations from my Advanced Data Structures course at Universidad Catolica San Pablo (2026).

| Folder | What it is | Input |
|---|---|---|
| `octree/` | Octree for 3D points: insert, exist and closest point. Exports the leaves to .obj for MeshLab | `aguila.xyz`, one `x y z` point per line (not included) |
| `kmeans-kdtree/` | k-Means for 2D points, brute force and with a KD-Tree | a file with 2D points (not included) |
| `dbscan/` | Classic DBSCAN and a version with a KD-Tree. Made with Mathias Ayllon | included |

## DBSCAN results

Average time of 9 runs with different parameters:

| Dataset | Classic | KD-Tree |
|---|---|---|
| cluto2d (2 dimensions) | 376 ms | 28 ms |
| letter16d (16 dimensions) | 6018 ms | 15306 ms |

The KD-Tree is about 13 times faster with 2 dimensions, but 2.5 times slower with 16. With many dimensions the tree cannot discard many points, so it does extra work. This problem is called the curse of dimensionality.

## Run

    cd dbscan/kdtree
    g++ -O2 -std=c++17 DBSCAN_KDTree.cpp -o dbscan
    ./dbscan

For k-Means, give the file name:

    ./kmeans points.csv

## Related

[sb-tree](https://github.com/ekials/sb-tree): my final project, a tree of spheres for vector search.