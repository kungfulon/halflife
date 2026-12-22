#ifndef HL_ENGINE_DOWNLOAD_H
#define HL_ENGINE_DOWNLOAD_H

#ifdef __cplusplus
extern "C" {
#endif

void CL_HTTPStop_f( void );
void CL_QueueHTTPDownload( const char *filename );
int CL_GetDownloadQueueSize( void );
int CL_CanUseHTTPDownload( void );
void CL_MarkMapAsUsingHTTPDownload( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DOWNLOAD_H
