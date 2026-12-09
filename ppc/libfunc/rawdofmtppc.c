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
#include <exec/memory.h>
#include <powerpc/powerpc.h>
#include <powerpc/portsPPC.h>
#pragma pack(pop)

#include "../libfunc.h"
#include "../support.h"
#include "../../src/powerpc.h"
#include "../../src/constants.h"

#define DFUNC(x) x

APTR L_RawDoFmtPPC(struct PrivatePPCBase* PowerPCBase, STRPTR formatstring, APTR datastream, APTR (*putchproc)(APTR, UBYTE), APTR putchdata)
{
    DFUNC(kprintf("[PPC] powerpc.library/RawDoFmtPPC('%s', %08x, %08x, %08x)\n", formatstring, datastream, putchproc, putchdata));

    ULONG sLength;      //F3: 32 bits, as WarpOS and 17.13b count; a UBYTE printed 44 of 300 characters, and none of 256
    STRPTR stringPtr;
    struct RDFData rdfData;

    if (putchproc == (APTR)1)
    {
        return PowerPCBase;   //emulate real WarpOS where r3 is not changed (and so is PowerPCBase)
    }

    rdfData.rd_DataStream = datastream;
    rdfData.rd_PutChData = putchdata;
    rdfData.rd_FormatString = formatstring;

    UBYTE currChar;

    while ((currChar = rdfData.rd_FormatString[0]) != 0)
    {
        rdfData.rd_FormatString += 1;
        if (currChar == '%')
        {
            rdfData.rd_BufPointer = (STRPTR)&rdfData.rd_Buffer;
            currChar = rdfData.rd_FormatString[0];
            ULONG flag = 0;
            if (currChar == '-')        //flag->left align
            {
                flag |= RDFF_JUSTIFY;
                rdfData.rd_FormatString += 1;
            }
            currChar = rdfData.rd_FormatString[0];
            if (currChar == '0')        //flag->prepends zeros
            {
                flag |= RDFF_PREPEND;
            }
            LONG prependNum = getNum(&rdfData);
            rdfData.rd_TruncateNum = 0;
            currChar = rdfData.rd_FormatString[0];
            if (currChar == '.')        //precision
            {
                rdfData.rd_FormatString += 1;
                rdfData.rd_TruncateNum = getNum(&rdfData);
            }
            currChar = rdfData.rd_FormatString[0];
            if (currChar == 'l')        //length->long
            {
                flag |= RDFF_LONG;
                rdfData.rd_FormatString += 1;
            }
            currChar = rdfData.rd_FormatString[0];
            rdfData.rd_FormatString += 1;
            switch (currChar)
            {
                case 'd':    //type->signed decimal number
                case 'D':
                {
                    MakeDecimal(&rdfData, TRUE, AdjustParam(&rdfData, flag));
                    goto FmtOutput;
                }
                case 'x':    //type->hexidecimal number
                case 'X':
                {
                    MakeHex(&rdfData, flag, AdjustParam(&rdfData, flag));
                    goto FmtOutput;
                }
                case 's':    //type->null-terminated string
                {
                    if (!(stringPtr = (STRPTR)AdjustParamInt(&rdfData)))
                    {
                        break;
                    }
                    rdfData.rd_BufPointer = stringPtr;
                    goto StrOutput;
                }
                case 'b':    //type->bcpl string
                {
                    if (!(stringPtr = (STRPTR)AdjustParamInt(&rdfData)))
                    {
                        break;
                    }
                    stringPtr = (STRPTR)((ULONG)stringPtr << 2);

                    sLength = stringPtr[0];

                    if (!(sLength))
                    {
                        break;
                    }

                    stringPtr += 1;
                    sLength -= 1;
                    if (stringPtr[sLength])
                    {
                        sLength += 1;
                    }
                    rdfData.rd_BufPointer = stringPtr;
                    goto BStrOutput;
                }
                case 'u':    //type->unsigned decimal number
                case 'U':
                {
                    MakeDecimal(&rdfData, FALSE, AdjustParam(&rdfData, flag));
                    goto FmtOutput;
                }
                case 'c':    //type->char
                {
                    rdfData.rd_BufPointer[0] = AdjustParam(&rdfData, flag);
                    rdfData.rd_BufPointer += 1;

          FmtOutput:
                    rdfData.rd_BufPointer[0] = 0;
                    rdfData.rd_BufPointer = (STRPTR)&rdfData.rd_Buffer;

          StrOutput:
                    sLength = -1;
                    STRPTR filler = rdfData.rd_BufPointer;
                    while (filler[0])
                    {
                        sLength -= 1;
                        filler += 1;
                    }
                    sLength = ~sLength;

         BStrOutput:
                    /*
                     * F1: THE PRECISION IS A MAXIMUM. With none, the whole
                     * length; otherwise the smaller of the two. MATCHES WarpOS
                     * (powerpc.p:14370-14376, "cut if neccesary") and 17.13b
                     * (ppcfunctions.p:9676-9682). The test was inverted, from
                     * 17.15: "%.8s" printed all of a longer string, and
                     * "%.10s" of "abc" its end byte and the six after it.
                     */
                    if ((!(rdfData.rd_TruncateNum)) || (sLength <= rdfData.rd_TruncateNum))
                    {
                        rdfData.rd_TruncateNum = sLength;
                    }

                    prependNum = prependNum - rdfData.rd_TruncateNum;
                    if (prependNum < 0)
                    {
                        prependNum = 0;
                    }

                    if (!(flag & RDFF_JUSTIFY))
                    {
                        PerformPad(&rdfData, flag, putchproc, prependNum);
                    }

                    if (rdfData.rd_TruncateNum)
                    {
                        for (ULONG i = 0; i < rdfData.rd_TruncateNum; i++)
                        {
                            UBYTE currChar = rdfData.rd_BufPointer[0];
                            rdfData.rd_BufPointer += 1;

                            if (putchproc)
                            {
                                rdfData.rd_PutChData  = putchproc(rdfData.rd_PutChData, currChar);
                            }
                            else
                            {
                                STRPTR myData = (STRPTR)rdfData.rd_PutChData;
                                myData[0] = currChar;
                                rdfData.rd_PutChData = (APTR)((ULONG)rdfData.rd_PutChData + 1);
                            }
                        }
                    }

                    if (flag & RDFF_JUSTIFY)
                    {
                        PerformPad(&rdfData, flag, putchproc, prependNum);
                    }
                    break;
                }
                default:
                {
                    if (!(putchproc))
                    {
                        STRPTR myData = (STRPTR)rdfData.rd_PutChData;
                        myData[0] = currChar;
                        rdfData.rd_PutChData = (APTR)((ULONG)rdfData.rd_PutChData + 1);
                    }
                    else
                    {
                        rdfData.rd_PutChData = putchproc(rdfData.rd_PutChData, currChar);
                    }
                }
            }
        }
        else
        {
            if (!(putchproc))
            {
                STRPTR myData = (STRPTR)rdfData.rd_PutChData;
                myData[0] = currChar;
                rdfData.rd_PutChData = (APTR)((ULONG)rdfData.rd_PutChData + 1);
            }
            else
            {
                rdfData.rd_PutChData = putchproc(rdfData.rd_PutChData , currChar);
            }
        }
    }

    if (!(putchproc))
    {
        STRPTR myData = (STRPTR)rdfData.rd_PutChData;
        myData[0] = currChar;
        putchdata = (APTR)((ULONG)rdfData.rd_PutChData + 1);
    }
    else
    {
        rdfData.rd_PutChData = putchproc(rdfData.rd_PutChData , currChar);
    }

    return rdfData.rd_DataStream;
}
