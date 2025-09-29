typedef struct Node {
    int value;
    struct Node *next;
    struct Node *prev;
} Node;

typedef struct MyList {
	Node *head;
    Node *tail;
    int size;
    int max_size;
    //1. A mutex lock we would use in the implementation of our list to preserve synconisity and guard the Critical Section (CR) from race conditions.
    pthread_mutex_t lock;
    //2. a condition variable used to wake up any threads waiting to REMOVE an item from the list. It would signal (possibly waking up) any waiting threads that need items in the list to remove them. so -> Not_Empty is signaled.  
    pthread_cond_t not_empty;
    //3. another condition variable. Not_full is used to signal to any thread that wants to ADD items to the list. Should the list be full, the thread would be blocked from adding to the list. Therefore it would have to wait (or sleep) until signaled that it can finally add to the list. so -> Not_Full is signaled.
    pthread_cond_t not_full;
}MyList;

void mylist_init(struct MyList* lst, int max)
{
    //if the list does not exist or if max does not make sense.
     if (!lst || max <= 0)
        exit(1);

    //INIT list itself.
    lst->head = lst->tail = NULL;
    lst->size = 0;
    lst->max_size = max;

    //INIT mutex and conditions.
    if (pthread_mutex_init(&lst->lock, NULL) != 0)
        exit(1);
    if (pthread_cond_init(&lst->not_empty, NULL) != 0)
        exit(1);
    if (pthread_cond_init(&lst->not_full, NULL) != 0)
        exit(1);
}

void mylist_destroy(struct MyList* lst)
{
    //if the list does not exist, leave.
    if (!lst) return;

    pthread_mutex_lock(&lst->lock);

    //destroy list one node at a time.
    Node *currentNode = lst->head;
    while (currentNode) {
        Node *temporary_dtor = currentNode;
        currentNode = currentNode->next;
        free(temporary_dtor);
    }

    pthread_mutex_unlock(&lst->lock);

    //destroy the mutex and the conditions.
    pthread_mutex_destroy(&lst->lock);
    pthread_cond_destroy(&lst->not_empty);
    pthread_cond_destroy(&lst->not_full);
}

int mylist_size(struct MyList* lst)
{
    //A simple "getter" for the current size.
    //Lock the variable so it wouldnt change during this retrival of information.
    pthread_mutex_lock(&lst->lock);
    int size = lst->size;
    pthread_mutex_unlock(&lst->lock);
    return size;
}

void mylist_insert_head(struct MyList* lst, int val)
{
    //LOCK CS
    pthread_mutex_lock(&lst->lock);

    while(lst->size == lst->max_size)
    {
        pthread_cond_wait(&lst->not_full,&lst->lock);
        //1. Unlocks mutex.
        //2. Puts thread to "sleep" until not_full is signaled.
    }
    //INIT new node to add
    Node *node = malloc(sizeof(Node));

    if (!node)
    {
        pthread_mutex_unlock(&lst->lock);
        exit(1); 
    }

    node->value = val;
    node->next = lst->head;
    node->prev = NULL;

    if (lst->head) //essentially checks if the list is empty. If so sets this new and first item as the tail as well.
        lst->head->prev = node;
    else
        lst->tail = node;

    //set new list head.
    lst->head = node;
    //increase list size after adding item.
    lst->size++;

    //1. Signal that the list is not empty. we just added an item!
    pthread_cond_signal(&lst->not_empty);

    //2. Unlock the CS.
    pthread_mutex_unlock(&lst->lock);
}

void mylist_insert_tail(struct MyList* lst, int val)
{
    pthread_mutex_lock(&lst->lock);

    while(lst->size == lst->max_size)
    {
        pthread_cond_wait(&lst->not_full,&lst->lock);
        //1. Unlocks mutex.
        //2. Puts thread to "sleep" until not_full is signaled.
    }

     //INIT new node to add
    Node *node = malloc(sizeof(Node));

    if (!node)
    {
        pthread_mutex_unlock(&lst->lock);
        exit(1); 
    }

    node->value = val;
    node->next = NULL;
    node->prev = lst->tail;

    if(lst->tail) //essentially checks if the list is empty. If so sets this new and first item as the head as well.
        lst->tail->next = node;
    else
        lst->head = node;

    //set new list tail.
    lst->tail = node;
    //increase list size after adding item.
    lst->size++;

    //1. Signal that the list is not empty. we just added an item!
    pthread_cond_signal(&lst->not_empty);
    //2. Unlock the CS.
    pthread_mutex_unlock(&lst->lock);
}

int mylist_remove_head(struct MyList* lst)
{
    //lock the cs
    pthread_mutex_lock(&lst->lock);

    while(lst->size==0)
    {
        pthread_cond_wait(&lst->not_empty,&lst->lock);
        //1. Unlocks mutex.
        //2. Puts thread to "sleep" until not_empty is signaled.
    }

    //save a pointer to the current list head.
    Node *node = lst->head;
    //save the value from this node.
    int value = node->value;
    //move the head to the next node.
    lst->head = node->next;
    //check if there is still a node left in the list. (its possible head->next == NULL)
    if (lst->head)
        lst->head->prev = NULL;
    else //if it is empty make sure tail is NULL as well.
        lst->tail = NULL;

    //free the node and reduce the list size
    free(node);
    lst->size--;

    //1. Signal not_full because we just removed an item.
    pthread_cond_signal(&lst->not_full);
    //2. Unlock the CS
    pthread_mutex_unlock(&lst->lock);

    return value;

}

int mylist_remove_tail(struct MyList* lst)
{
    //lock the cs
    pthread_mutex_lock(&lst->lock);

    while (lst->size == 0) {
        pthread_cond_wait(&lst->not_empty, &lst->lock);
        //1. Unlocks mutex.
        //2. Puts thread to "sleep" until not_empty is signaled.
    }
    //save a pointer to the current list tail.
    Node *node = lst->tail;
    //save the value from this node.
    int value = node->value;
    //move the tail to the previous node.
    lst->tail = node->prev;
    //check if there is still a node left in the list. (its possible node->prev == NULL)
    if (lst->tail)
        lst->tail->next = NULL;
    else //if it is empty make sure head is NULL as well.
        lst->head = NULL;

    //free the node and reduce the list size
    free(node);
    lst->size--;
    //1. Signal not_full because we just removed an item.
    pthread_cond_signal(&lst->not_full);
    //2. Unlock the CS
    pthread_mutex_unlock(&lst->lock);

    return value;
}
