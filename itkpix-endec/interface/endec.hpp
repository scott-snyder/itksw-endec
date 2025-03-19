#ifdef TDAQ
    #include "itk/itkpix/endec/DataFmt.hpp"
    #include "itk/itkpix/endec/deccore.hpp"
    #include "itk/itkpix/endec/enccore.hpp"
    #include "itk/itkpix/endec/evtcallback.hpp"
    #include "itk/itkpix/endec/options.hpp"
    #include "itk/itkpix/endec/outcallback.hpp"
#else
    #include "itkpix-endec/interface/DataFmt.hpp"
    #include "itkpix-endec/interface/deccore.hpp"
    #include "itkpix-endec/interface/enccore.hpp"
    #include "itkpix-endec/interface/evtcallback.hpp"
    #include "itkpix-endec/interface/options.hpp"
    #include "itkpix-endec/interface/outcallback.hpp"
#endif