// breadth_first_search.c
// Compile with: gcc -O2 -static breadth_first_search.c -o breadth_first_search
// Single-file implementation of breadth-first search used for performance/testing comparisons.

#include <stdio.h>
#include <stdlib.h>

// Define the number of vertices in the graph.
// Using a macro allows easy tuning of workload size.
#define NUM_VERTICES 10000

// Define the number of random edges to insert into the graph.
// Chosen to create sparsity and stress pointer-chasing behavior.
#define NUM_EDGES 50000

// --Graph Structure (Adjacency List) 

// Single adjacency list entry representing an edge to a destination vertex.
// Allocated many times to represent the irregular memory layout of adjacency lists.
struct Node {
    // Index of the neighboring vertex.
    int dest;
    // Pointer to the next adjacency node in the linked list.
    struct Node* next;
};

// Wrapper holding the head pointer of a linked list of Node.
// Makes the array-of-lists representation explicit and allows future extension.
struct AdjList {
    // Pointer to the first node in the adjacency list.
    struct Node* head;
};

// Top-level graph container.
// Implements an adjacency list representation for sparse graphs and minimizes memory for absent edges.
struct Graph {
    // Number of vertices (size of the array).
    int V;
    // Dynamically allocated array of AdjList, one per vertex.
    struct AdjList* array;
};

// --Queue Structure (for BFS)

// Simple array-backed FIFO used to implement BFS visitation order.
// Using a contiguous array avoids many small allocations during BFS and is simpler than a linked queue.
struct Queue {
    // Fixed-size buffer sized conservatively to accommodate queued vertices.
    int items[50000];
    // Index tracking the front of the queue.
    int front;
    // Index tracking the rear of the queue.
    int rear;
};

// --Queue Helper Functions

// Allocate and initialize a Queue structure.
// Returns a heap-allocated queue pointer so caller can manage lifetime.
struct Queue* createQueue() {
    // Allocate storage for the queue structure.
    struct Queue* q = (struct Queue*)malloc(sizeof(struct Queue));
    // Mark queue as empty by convention: front == -1 and rear == -1.
    q->front = -1;
    // Mark queue as empty.
    q->rear = -1;
    // Return pointer to initialized queue.
    return q;
}

// Check whether the queue currently holds any elements.
// Returns non-zero when empty; 0 otherwise.
int isEmpty(struct Queue* q) {
    // Empty if rear is -1, matching convention used in enqueue and dequeue.
    return q->rear == -1;
}

// Push a value onto the queue's rear.
// Performs simple bound checking and updates front and rear indices.
void enqueue(struct Queue* q, int value) {
    // If rear is at the last index, the array buffer is full.
    if (q->rear == 49999) {
        // Report overflow; in a robust program we would resize or handle this gracefully.
        printf("Queue is full\n");
    } else {
        // If queue was empty, set front to first valid index.
        if (q->front == -1)
            q->front = 0;
        // Advance rear to the next free slot.
        q->rear++;
        // Store the enqueued value.
        q->items[q->rear] = value;
    }
}

// Remove and return the value at the front of the queue.
// Updates indices and resets the empty state when last element is removed.
int dequeue(struct Queue* q) {
    int item;
    // If queue is empty, report and return sentinel.
    if (isEmpty(q)) {
        printf("Queue is empty\n");
        // Sentinel value indicating error or empty; caller must handle it.
        item = -1;
    } else {
        // Read the front value to return.
        item = q->items[q->front];
        // Advance front index to the next element.
        q->front++;
        // If we moved past the rear, the queue becomes empty.
        if (q->front > q->rear) {
            // Reset to empty-state sentinel values.
            q->front = q->rear = -1;
        }
    }
    // Return the dequeued value or -1 on error.
    return item;
}
// --End Queue Functions

// Allocate and initialize a single adjacency list Node.
// The caller receives an owned heap allocation representing an edge to dest.
struct Node* newAdjListNode(int dest) {
    // Allocate node storage.
    struct Node* newNode = (struct Node*)malloc(sizeof(struct Node));
    // Set the destination vertex index.
    newNode->dest = dest;
    // Initialize next pointer to null; caller will link it into the list.
    newNode->next = NULL;
    // Return the newly created node.
    return newNode;
}

// Allocate and initialize a Graph with V vertices.
// Allocates the Graph header and an array of AdjList of length V.
// Initializes each list head to NULL to represent initially empty adjacency lists.
struct Graph* createGraph(int V) {
    // Allocate Graph container.
    struct Graph* graph = (struct Graph*)malloc(sizeof(struct Graph));
    // Store number of vertices for bounds checks and iteration.
    graph->V = V;
    // Allocate array of adjacency lists.
    graph->array = (struct AdjList*)malloc(V * sizeof(struct AdjList));
    // Initialize each adjacency list head to NULL.
    for (int i = 0; i < V; ++i)
        graph->array[i].head = NULL;
    // Return the initialized graph.
    return graph;
}

// Insert an undirected edge between src and dest by prepending nodes to both adjacency lists.
// Prepending is O(1) and causes many small allocations useful to illustrate pointer-chasing behavior.
void addEdge(struct Graph* graph, int src, int dest) {
    // Create node for src to dest edge.
    struct Node* newNode = newAdjListNode(dest);
    // Link the new node at the head of src's list.
    newNode->next = graph->array[src].head;
    // Update head pointer to the new node.
    graph->array[src].head = newNode;
    // Create node for dest to src edge to make the graph undirected.
    newNode = newAdjListNode(src);
    // Link into dest's list.
    newNode->next = graph->array[dest].head;
    // Update dest's list head.
    graph->array[dest].head = newNode;
}

// Perform breadth-first search starting from startVertex.
// Uses a visited array to avoid revisiting vertices.
// Uses our array-backed Queue to drive FIFO exploration order.
// Computes a simple checksum to have a deterministic output and to prevent the optimizer from removing the traversal.
void BFS(struct Graph* graph, int startVertex) {
    // Read number of vertices for allocation and bounds.
    int V = graph->V;
    // Allocate and zero-initialize visited flags; calloc sets all entries to 0.
    int* visited = (int*)calloc(V, sizeof(int));
    
    // Create a queue to hold vertices to visit in FIFO order.
    struct Queue* q = createQueue();
    
    // Mark the starting vertex as visited to prevent immediate re-enqueue.
    visited[startVertex] = 1;
    // Seed the BFS by enqueuing the start vertex.
    enqueue(q, startVertex);
    
    // Accumulate vertex indices to produce a reproducible summary of traversal.
    long checksum = 0;
    
    // Continue until no vertices remain to process.
    while (!isEmpty(q)) {
        // Dequeue the next vertex to process.
        int currentVertex = dequeue(q);
        // Update checksum to reflect that this vertex was visited.
        checksum += currentVertex;
        
        // Get the head of the adjacency list for the current vertex.
        struct Node* temp = graph->array[currentVertex].head;
        
        // Visit each neighbor in the linked list.
        while (temp) {
            // Read neighbor index.
            int adjVertex = temp->dest;
            
            // If neighbor has not been visited yet, mark and enqueue it.
            if (visited[adjVertex] == 0) {
                // Mark as visited immediately to avoid duplicate enqueues.
                visited[adjVertex] = 1;
                // Enqueue neighbor for later processing.
                enqueue(q, adjVertex);
            }
            // Advance to next adjacency entry.
            temp = temp->next;
        }
    }
    
    // Print checksum as a compact verification of traversal.
    printf("BFS traversal checksum: %ld\n", checksum);
    // Free visited array to avoid a memory leak.
    free(visited);
    // Free the heap-allocated queue structure.
    free(q);
}



// Main entry point: builds graph, runs BFS traversals, and prints checksums for verification.
int main() {
    // Set V from compile-time constant to drive graph size.
    int V = NUM_VERTICES;
    // Allocate and initialize an empty graph with V vertices.
    struct Graph* graph = createGraph(V);

    // Build Graph
    // Seed the PRNG with a fixed value so each program run uses the same sequence of pseudo-random numbers.
    // This reproducibility is important for fair performance comparisons across different simulations and runs.
    srand(42);
    // Add random edges; this involves many small scattered mallocs and pointer writes.
    // Stresses the cache with irregular access patterns.
    for (int i = 0; i < NUM_EDGES; i++) {
        // Choose a random source vertex in range [0, V).
        int src = rand() % V;
        // Choose a random destination vertex in range [0, V).
        int dest = rand() % V;
        // Avoid creating self-loops which are typically not useful for BFS examples.
        if (src != dest) {
            // Insert the undirected edge into the adjacency lists.
            addEdge(graph, src, dest);
        }
    }

    // BFS Traversal (Irregular Pointer Chasing)
    // Informational output indicating which traversal is about to run.
    // Helpful when running long experiments to track progress.
    printf("Starting BFS from vertex 0...\n");
    // Run BFS starting from vertex 0 to exercise the graph structure.
    // This is the measured workload whose performance is being evaluated.
    BFS(graph, 0);
    
    // Additional Traversal
    // Informational output indicating the second traversal starting point.
    printf("Starting BFS from vertex %d...\n", V/2);
    // Run BFS starting from the middle vertex to exercise different regions of the graph.
    BFS(graph, V/2);

    // Return success to the operating system.
    return 0;
}
