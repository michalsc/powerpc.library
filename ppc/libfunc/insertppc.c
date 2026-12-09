// Copyright (c) 2019-2021, 2024, 2026 Dennis van der Boon
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.


#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <powerpc/powerpc.h>
#pragma pack(pop)

#include "../support.h"

#define DFUNC(x) /* x */

NOSWITCH void L_InsertPPC(struct PrivatePPCBase *, struct List *list, struct Node *node, struct Node *pred)
{
    DFUNC(kprintf("[PPC] powerpc.library/InsertPPC(%08x, %08x, %08x)\n", list, node, pred));

    /* No predecessor: the node becomes the head of the list */
    if (pred == NULL)
    {
        node->ln_Succ = list->lh_Head;
        node->ln_Pred = (struct Node *)&list->lh_Head;
        list->lh_Head->ln_Pred = node;
        list->lh_Head = node;
        return;
    }

    struct Node *succ = pred->ln_Succ;

    /* Regular case: insert right after pred */
    if (succ)
    {
        node->ln_Succ = succ;
        node->ln_Pred = pred;
        succ->ln_Pred = node;
        pred->ln_Succ = node;
        return;
    }

    /*
        A pred without successor is the list's tail marker (&lh_Tail):
        the node goes before it, i.e. it becomes the last node.
    */
    struct Node *predPred = pred->ln_Pred;

    node->ln_Succ = pred;
    node->ln_Pred = predPred;
    pred->ln_Pred = node;
    predPred->ln_Succ = node;
}
