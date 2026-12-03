# Final Project Design Log
**Author:** <Hector Perez> · **P2 code used:** <my own> · **P3 code used:** <my own>
**Tools used:** While completing this projects I used tools such as VS Code to complete and edit the project, as well as 
for formatting for ease of understanding the code. Furthermore, ChatGPT/Codex was utilized to explain certain C++ concepts
along with formatting along with assisting me with understanding code and potential errors. Furthermore, Codex was used for compiler debugging and assiting me in drafting the design log.



## 1. LRU cache: why get and put are O(1)

     An unordered_map was used to map each key to each adress of its node in the doubly linked list. This allows get() to find the node with an average O(1) time. Furthermore, teh same node stores the value along with teh prev and next pointers used to update its own position. The head being the most recently used entry, while the tail is the least recently used.

     When get() hits for a middle node X, it is first unlinked. If P, the predecessor to X, and N, the successor to X, P->next = N and N->prev = P. X->prev is set to null and X->next is set to the old head, point the old head's prev back to X, and set head_ to X in order to move X to the front. Lastly, the map still points to the same node as its adress stays the same. 

     Put() evicts and entry, unlink the old tail. Set the predecessor's next to nullptr and move tail_ to that predecessor. If the victim was the only node, both head_ and tail_ become nullptr. Erase the victim's key from the mpa before deleting it. Set the new node's prev to nullptr and the next to the current head. If that head exists, set its prev to the new node. If the list is empty, set tail_ to the new node. Finally, set head_ to the new node and store its address in the map. 

     Finally, both operations have O(1) time complexity as the both perform a fixed number of hash table operations and pointer updates, regardless opf cache size.

 
## 2. Heap and top_k

     I employed a min-heap with a maximum capacity of k values. The smallest of the k biggest values seen thus far is the heap's root once it is full. I take off the root and add the new value if the subsequent value is greater than the root. If not, I avoid it. Because there are only k entries in the heap, each comparison with the root takes O(1), and each replacement takes O(log k). The total time is therefore O(n log k). I reverse the outcome to return the bigger values first because popping the heap at the end yields the chosen values in ascending order.

     Top_k took 33.37 ms and sorting the entire input took 93.16 ms in my test with 100,000 random integers and k = 10. The same ten values were returned by both approaches. Because the heap only kept the order required to choose ten values, but the full sort ordered all 100,000, it was roughly 2.8 times faster in this run.



## 3. BST height
     I added IDs 1 through 1,000 to two trees. A height of 1,000 was obtained by placing them in ascending order, and a height of 22 was obtained by inserting the identical IDs in shuffling order. Every new ID with ascending IDs is greater than every existing ID in the tree, making it the right child of the preceding node. As a result, a single chain is produced. In the worst scenario, lookup takes O(n) because find(1000) visits all 1,000 nodes in that tree. The longest lookup path in the shuffled tree visits a maximum of 22 nodes.

     A self balancing BST such as an AVL tree would fix the worst-case height. An AVL tree uses roations after insertions and removals to keep its heigh O(log n), which also bounds the worst case cost of find() to O(log n) as well.

## 4. Three colors in DFS

     During DFS, I track a skill using three colors. Black indicates that all of the skill's prerequisites have been met, white indicates that the skill hasn't been visited, and gray indicates that it is currently on the DFS route. Because it returns to a talent that is already on the current route, an edge to a gray skill ends a cycle. Since a black skill is already in the load order, an edge to that skill can be omitted.

     Assume, for instance, that a requires b and c, and that both b and c require d. DFS marks it black after visiting d through b first. A two-state check that considers each revisit as a cycle would indicate a false cycle when it returns to d via c. D is identified as a shared need by the three-color check, which ignores it on the second visit. The load order d, b, c, an is produced by appending each talent after its needs have been processed.

## 5. Inverted index vs. linear scan

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | 0.101144 | 0.650524 |
| 1,000 | 0.299125 | 6.48065 |
| 5,000 | 1.2703 | 32.5801 |

     The same query was ran 100 times with each search method at each document count and verified that both methods returned equal results. The index was bult before timing, so the table measures average query time. The linear search reads every document for each query. The inverted index looks up the postings list for the query words and scores only the documents listed there. 

     In this test, the index was about 6.4 times faster with 100 documents and 25.6 times faster with 5,000 documents. As the collection grew, the index search still took longer due to  the posting lists got bigger. However, for this dataset, processing those lists scaled better than scanning the whole collection for each query.

## 6. Threat model

     The default policy chain rejects the unlisted programs and command lines that have blocked patterns. In addition, it also requires confirmation for selected programs and limits how many requests can pass within a time window. Allowed interpreters such as python3 can express many operations, so checking the program name and matching text pattersn cannot establish that its behaviour is safe. My harness only simulates execution. A system that executes real commands would also need isolation and restricted permissions.

## 7. What I would design differently

     One change I would make is to replace the plain BST in MemoryIndex with an AVL tree. Within my tests, inserting IDs in ascending order produced a height of 1000, while shuffling the same IDs reduced the height to 22. Since memory IDs normally arrive in order, this matters for the way the harness would use the tree. An AVL tree would use roatations after insertions and removals to keep its height logarithmic. The trade off is needing to store heigh information and adding rotation logic, especially for removal. I would rerun the ordered and shuffled insertion tests and compare both tree heigh and lookup time to see whether the change was worth teh added complexity. 